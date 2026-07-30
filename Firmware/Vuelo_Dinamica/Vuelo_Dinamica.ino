/*
 * IGNIS-1 — Firmware de vuelo: caracterizacion dinamica
 * =====================================================================
 * Caja negra instrumentada del vuelo. Registra dos acelerometros a 500 Hz
 * en binario a microSD, altimetro barometrico a 25 Hz en CSV, y transmite
 * telemetria + numero de secuencia por LoRa a 1 Hz.
 *
 * Diseno: docs/Rediseno_v2_Dinamica.md y Documentation/Experimento_Dinamica_Vuelo.md
 *
 * ARQUITECTURA (2 nucleos)
 *   esp_timer 2000 us  ->  notifica a taskMuestreo
 *   taskMuestreo (core 1, prio 20): unica dueña del bus I2C. Lee ambos MPU
 *       por rafaga, cada 20 ticks lee tambien el BME280, y corre la maquina
 *       de estados. NUNCA espera a la SD, a LoRa ni al GPS.
 *   taskCasa (core 0, prio 5): vacia el buffer a la SD en bloques, parsea
 *       GPS, escribe CSV, transmite LoRa, buzzer y LED. No toca el I2C.
 *
 *   El buffer de 32 KB entre ambas absorbe los picos de latencia de la SD
 *   (100-200 ms). Si aun asi se llena, la muestra se pierde pero queda
 *   marcada en flags: el hueco se reporta, no se oculta.
 *
 * POR QUE EL BAROMETRO SE LEE EN LA TAREA DE MUESTREO
 *   Los MPU consumen ~720 us de los 2000 us de cada tick. En esa holgura
 *   cabe la lectura del BME (~700 us) sin retrasar el siguiente tick. Si el
 *   BME se leyera desde la otra tarea habria dos dueños del bus I2C: o se
 *   corrompe, o el mutex mete un retraso periodico de 25 Hz que ensuciaria
 *   justo el espectro que queremos medir.
 *
 * DATO CRUDO SAGRADO
 *   Al binario se escriben los enteros tal como salen del MPU, SIN restar
 *   offsets. La calibracion se calcula al arranque, se usa solo para la
 *   maquina de estados, y se guarda en la cabecera del CSV para que el
 *   analisis en tierra la aplique. Asi un error de calibracion nunca
 *   destruye los datos de vuelo.
 *
 * PIN-MAP (ESP32 DevKit 40p) — ver Rediseno_v2_Dinamica.md seccion 6
 *   I2C  SDA/SCL ......... 33 / 32    (MPU6050 0x68 y 0x69, BME280 0x76)
 *   SPI  SCK/MISO/MOSI ... 18 / 19 / 23
 *   LoRa CS/RST/DIO0 ..... 5 / 14 / 26
 *   microSD CS ........... 13
 *   MPU1_INT ............. 27          (solo diagnostico de salud)
 *   Piezo PZ1 / PZ2 ...... 35 / 36    (ADC1, cosecha de energia)
 *   Buzzer / LED ......... 25 / 4
 *   GPS  RX2/TX2 ......... 16 / 17    (NEO-6M 9600 baud)
 *
 * LIBRERIAS: Adafruit BME280, Adafruit Unified Sensor, TinyGPSPlus,
 *            LoRa (Sandeep Mistry), SD (incluida).
 *   El MPU6050 NO usa libreria: a 500 Hz el overhead de Adafruit_MPU6050
 *   (una transaccion por eje y conversion a float) no cabe en el presupuesto
 *   de tiempo. Se leen los 14 registros de golpe.
 *
 * COMPILAR / SUBIR
 *   arduino-cli compile --fqbn esp32:esp32:esp32 Firmware/Vuelo_Dinamica/
 *   arduino-cli upload -p /dev/ttyUSB0 --fqbn esp32:esp32:esp32 Firmware/Vuelo_Dinamica/
 */

#include <Wire.h>
#include <SPI.h>
#include <SD.h>
#include <LoRa.h>
#include <TinyGPSPlus.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_BME280.h>
#include "esp_timer.h"
#include "freertos/stream_buffer.h"

// ===================== CONFIGURACION =====================

#define MODO_BANCO   0        // 1 = umbrales bajos para probar agitando en mesa

#define F_MUESTREO   500      // Hz — Nyquist 250, DLPF del MPU en 184
#define PERIODO_US   (1000000 / F_MUESTREO)
#define TICKS_BARO   20       // 500/20 = 25 Hz de barometro
#define BUF_BYTES    32768    // ~2.0 s de colchon a 16 KB/s
#define REG_POR_BLOQUE 127    // 32 B cabecera + 127*32 B = 4096 B exactos
#define MS_BLOQUE_MAX  2000   // fuerza bloque parcial si no se llena
#define MS_FLUSH       2000   // sincroniza la SD (perdida maxima al impacto)
#define MS_TELEM       1000
#define N_HIST_ALT   25       // 25 muestras a 5 Hz = ventana de 5 s

#define LORA_FREQ    433E6
#define LORA_SYNC    0x12     // debe coincidir con RX_GroundStation.ino

// Pines
#define I2C_SDA 33
#define I2C_SCL 32
#define SPI_SCK 18
#define SPI_MISO 19
#define SPI_MOSI 23
#define LORA_CS 5
#define LORA_RST 14
#define LORA_DIO0 26
#define SD_CS 13
#define MPU1_INT 27
#define BUZZER 25
#define LED 4
#define GPS_RX 16
#define GPS_TX 17
// Cosecha piezoelectrica: dos canales con masas punta distintas (f0 ~80 y
// ~200 Hz) para medir la distribucion espectral de la energia almacenada, no
// solo el total. Cada canal: piezo -> puente Schottky -> C_MED -> divisor 1M/1M.
// GPIO35 y GPIO36 son ADC1, input-only y sin pull-up interno: entradas
// analogicas limpias. GPIO35 heredo la pista que dejo MPU2_INT al salir del bus.
#define PZ1_ADC 35
#define PZ2_ADC 36
static const float PZ_DIV    = 2.0f;      // divisor 1M/1M -> V_cap = 2 x V_adc
// C_MED y TAU_EF son valores MEDIDOS, no nominales, y hay que actualizarlos aqui
// despues de calibrar cada placa. Por que importa:
//  - El electrolitico es +-20% y su error entra directo y completo en E_alm, o
//    sea pesa mas que cualquier perdida del circuito. Medir con LCR o por
//    descarga contra una resistencia conocida.
//  - TAU_EF es la fuga REAL del nodo, que tiene dos caminos en paralelo: el
//    divisor (2M x 220u = 484 s, 2 uA a 4 V) y la fuga propia del electrolitico,
//    del mismo orden o mayor a esa tension. Por eso 484 s es solo el limite
//    superior y no se puede calcular en papel: se mide cargando el cap a ~4 V y
//    registrando el decaimiento 10 min con este mismo firmware.
// Ambos van a la cabecera del CSV para que el analisis en tierra sea
// autocontenido. Valores abajo = nominales, PENDIENTES de calibracion.
static const float PZ_C_MED  = 220e-6f;   // faradios (medido por unidad)
static const float PZ_TAU_EF = 484.0f;    // segundos (medido; 484 = cota superior)
#define MS_PIEZO 50                       // 20 Hz: el voltaje del cap sube lento

// Direcciones I2C
#define ADDR_MPU1 0x68        // U21, AD0 -> GND
#define ADDR_MPU2 0x69        // U25, AD0 -> +3V3
#define ADDR_BME  0x76

// Escalas del MPU6050 en +-16 g y +-2000 deg/s
static const float LSB_POR_G   = 2048.0f;
static const float LSB_POR_DPS = 16.4f;

// Umbrales de la maquina de estados (g y m/s). Afinar con drop test.
#if MODO_BANCO
static const float TH_BOOST_G = 1.8f, TH_COAST_G = 1.2f, TH_CHOQUE_G = 3.0f, TH_VV_DESC = -0.5f;
#else
static const float TH_BOOST_G = 3.0f, TH_COAST_G = 1.5f, TH_CHOQUE_G = 8.0f, TH_VV_DESC = -2.0f;
#endif
static const uint16_t N_BOOST  = F_MUESTREO / 10;   // 100 ms sostenidos
static const uint16_t N_COAST  = F_MUESTREO / 5;    // 200 ms
static const uint16_t N_TIERRA = F_MUESTREO * 5;    // 5 s quieto

// ===================== TIPOS =====================

enum Estado : uint8_t { PAD = 0, BOOST = 1, COAST = 2, DESCENSO = 3, ATERRIZADO = 4 };
static const char *NOMBRE_ESTADO[] = { "PAD", "BOOST", "COAST", "DESC", "LAND" };

// bits de RegIMU.flags
#define F_SAT1    0x01        // MPU1 saturado (algun eje en el tope de escala)
#define F_SAT2    0x02
#define F_HUECO   0x04        // se perdieron muestras antes de esta
#define F_ERR1    0x08        // fallo la lectura I2C del MPU1
#define F_ERR2    0x10

struct __attribute__((packed)) RegIMU {   // 32 B exactos
  uint32_t t_us;              // micros() — desborda a los 71 min, el decoder lo destuerce
  int16_t  a1[3], g1[3];      // CRUDO, sin offsets
  int16_t  a2[3], g2[3];      // CRUDO
  uint8_t  estado;
  uint8_t  flags;
  uint16_t dt_us;             // periodo real medido: el jitter queda registrado
};

struct __attribute__((packed)) CabBloque { // 32 B exactos
  uint32_t magic;             // 'IGN1'
  uint32_t n_bloque;
  uint32_t t_us;              // del primer registro del bloque
  uint16_t n_reg;
  uint16_t flags;
  uint32_t n_perdidas;        // acumulado desde el arranque
  uint32_t n_saturadas;       // acumulado
  uint8_t  reservado[8];
};
#define MAGIC_IGN1 0x314E4749UL   // "IGN1" little-endian

// El decodificador en tierra (analisis_vuelo.py) asume estos tamanos exactos.
// Si el compilador mete relleno, el binario del vuelo queda ilegible.
static_assert(sizeof(RegIMU) == 32, "RegIMU debe medir 32 B");
static_assert(sizeof(CabBloque) == 32, "CabBloque debe medir 32 B");

// ===================== ESTADO GLOBAL =====================

static StreamBufferHandle_t sb;
static TaskHandle_t hMuestreo;
static Adafruit_BME280 bme;
static TinyGPSPlus gps;
static File fBin, fCsv;

static volatile bool okMPU1 = false, okMPU2 = false, okBME = false;
static volatile bool okSD = false, okLoRa = false;

// offsets de calibracion (solo para la maquina de estados; el log va crudo)
static float axOff = 0, ayOff = 0, azOff = 0, gxOff = 0, gyOff = 0, gzOff = 0;
static bool  calibrado = false;

// publicadas por taskMuestreo, leidas por taskCasa (float de 32 bits = atomico)
static volatile uint8_t  estado = PAD;
static volatile float    altAGL = 0, vvBaro = 0, presHPa = 0, tempC = 0;
// Humedad relativa: NO es opcional. LASC SCSM Ed7 R02, SAT 1.1.2 exige que la
// mision recolecte al menos temperatura, humedad y presion del aire (GEN 4.1.2
// la vuelve obligatoria). Se registra en el CSV, que es suficiente: la norma
// admite "stored on-board or transmitted by radio".
static volatile float    humRel = 0;
// Voltaje en el capacitor de medicion de cada canal piezo, ya corregido por el
// divisor. La energia se calcula en tierra:
//
//   E_alm = 1/2 C_med V^2   -> energia electrica neta ALMACENADA en el cap.
//
// No es "energia cosechada": entre la ceramica y el cap se pierde en los diodos
// del puente, en la impedancia interna del piezo, en el divisor y en las fugas,
// asi que E_alm <= E_gen <= E_mec y solo E_alm se mide. La energia que ENTRO al
// cap se reconstruye en tierra integrando tambien la fuga:
//
//   E_in(t) = integral de  V ( C_med dV/dt + V/R_ef ) dt,  R_ef = TAU_EF/C_MED
//
// El error residual va en direccion conservadora (subestima).
static volatile float    pz1V = 0, pz2V = 0;
static volatile float    gPico = 0;      // |a| maximo desde el ultimo paquete
static volatile float    vibRms = 0;     // RMS de alta frecuencia de |a|
static volatile uint32_t nPerdidas = 0, nSaturadas = 0, nMuestras = 0;
static volatile uint32_t nBloque = 0;

// contadores de salud por INT (ISR)
static volatile uint32_t nInt1 = 0;
static void IRAM_ATTR isrInt1() { nInt1++; }

// ===================== DRIVER MINIMO MPU6050 =====================

static bool mpuEscribir(uint8_t addr, uint8_t reg, uint8_t val) {
  Wire.beginTransmission(addr);
  Wire.write(reg);
  Wire.write(val);
  return Wire.endTransmission() == 0;
}

// Lee los 14 registros 0x3B..0x48 (accel, temp, gyro) en una sola transaccion.
// A 400 kHz toma ~360 us; dos MPU = 720 us de los 2000 us disponibles.
static bool mpuLeer(uint8_t addr, int16_t *a, int16_t *g) {
  Wire.beginTransmission(addr);
  Wire.write(0x3B);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom((uint16_t)addr, (uint8_t)14, true) != 14) return false;
  uint8_t b[14];
  for (int i = 0; i < 14; i++) b[i] = Wire.read();
  a[0] = (int16_t)((b[0] << 8) | b[1]);
  a[1] = (int16_t)((b[2] << 8) | b[3]);
  a[2] = (int16_t)((b[4] << 8) | b[5]);
  // b[6..7] = temperatura del MPU, no se registra
  g[0] = (int16_t)((b[8]  << 8) | b[9]);
  g[1] = (int16_t)((b[10] << 8) | b[11]);
  g[2] = (int16_t)((b[12] << 8) | b[13]);
  return true;
}

static bool mpuInit(uint8_t addr) {
  if (!mpuEscribir(addr, 0x6B, 0x80)) return false;   // reset
  delay(100);
  if (!mpuEscribir(addr, 0x6B, 0x01)) return false;   // reloj = PLL con eje X del gyro
  delay(10);
  mpuEscribir(addr, 0x1A, 0x01);   // CONFIG: DLPF 184 Hz -> anti-alias para 500 Hz
  mpuEscribir(addr, 0x19, 0x01);   // SMPLRT_DIV=1 -> 1000/(1+1) = 500 Hz
  mpuEscribir(addr, 0x1B, 0x18);   // GYRO_CONFIG  +-2000 deg/s
  mpuEscribir(addr, 0x1C, 0x18);   // ACCEL_CONFIG +-16 g
  mpuEscribir(addr, 0x37, 0x00);   // INT push-pull, activo alto
  mpuEscribir(addr, 0x38, 0x01);   // INT_ENABLE: data ready (solo diagnostico)
  int16_t a[3], g[3];
  return mpuLeer(addr, a, g);      // confirma que responde
}

static inline bool saturado(const int16_t *a) {
  for (int i = 0; i < 3; i++) if (a[i] >= 32700 || a[i] <= -32700) return true;
  return false;
}

// ===================== CALIBRACION =====================

// Promedia en reposo. Si la placa se mueve durante la medicion NO calibra:
// mas vale sin offsets que con offsets falsos.
static void calibrar(int n = 1000) {
  Serial.printf("[CAL] %d muestras, no mover...\n", n);
  double sa[3] = {0}, sg[3] = {0};
  int16_t minA = 32767, maxA = -32768;
  int ok = 0;
  for (int i = 0; i < n; i++) {
    int16_t a[3], g[3];
    if (mpuLeer(ADDR_MPU1, a, g)) {
      for (int k = 0; k < 3; k++) { sa[k] += a[k]; sg[k] += g[k]; }
      if (a[2] < minA) minA = a[2];
      if (a[2] > maxA) maxA = a[2];
      ok++;
    }
    delayMicroseconds(1500);
  }
  if (ok < n / 2) { Serial.println(F("[CAL] FALLO: pocas lecturas")); return; }

  // excursion de az durante la medicion: > 0.15 g = alguien la movio
  if ((maxA - minA) > (int)(0.15f * LSB_POR_G)) {
    Serial.printf("[CAL] OMITIDA: la placa se movio (rango az %.2f g)\n",
                  (maxA - minA) / LSB_POR_G);
    return;
  }
  axOff = sa[0] / ok;  ayOff = sa[1] / ok;  azOff = sa[2] / ok - LSB_POR_G;
  gxOff = sg[0] / ok;  gyOff = sg[1] / ok;  gzOff = sg[2] / ok;
  calibrado = true;
  Serial.printf("[CAL] accel %.1f %.1f %.1f | gyro %.1f %.1f %.1f (LSB)\n",
                axOff, ayOff, azOff, gxOff, gyOff, gzOff);
}

// ===================== TAREA DE MUESTREO (core 1) =====================

// El callback de esp_timer corre en contexto de tarea (dispatch TASK),
// no en ISR: por eso xTaskNotifyGive y no la variante FromISR.
static void cbTimer(void *arg) { xTaskNotifyGive(hMuestreo); }

static void taskMuestreo(void *arg) {
  RegIMU r;
  uint32_t tPrev = micros();
  uint16_t cBoost = 0, cCoast = 0, cTierra = 0, tick = 0, tickHum = 0;
  float mediaA = 1.0f, varA = 0.0f;      // EMA para el RMS de vibracion
  const float alfa = 0.01f;              // ventana ~0.2 s a 500 Hz
  bool huecoPendiente = false;

  // referencia barometrica: se promedia en los primeros 2 s, en rampa
  double sumP = 0; int nP = 0; float P0 = 0;
  float altPrev = 0; uint32_t tAltPrev = 0;
  float hist[N_HIST_ALT] = {0}; int iHist = 0, nHist = 0; uint32_t tHist = 0;

  for (;;) {
    ulTaskNotifyTake(pdFALSE, portMAX_DELAY);

    uint32_t t = micros();
    uint32_t dt = t - tPrev;
    tPrev = t;
    r.t_us  = t;
    r.dt_us = (uint16_t)(dt > 65535 ? 65535 : dt);
    r.flags = huecoPendiente ? F_HUECO : 0;
    huecoPendiente = false;

    // ---- acelerometros: todos los ticks ----
    if (okMPU1) { if (!mpuLeer(ADDR_MPU1, r.a1, r.g1)) r.flags |= F_ERR1; }
    else        { memset(r.a1, 0, 6); memset(r.g1, 0, 6); r.flags |= F_ERR1; }
    if (okMPU2) { if (!mpuLeer(ADDR_MPU2, r.a2, r.g2)) r.flags |= F_ERR2; }
    else        { memset(r.a2, 0, 6); memset(r.g2, 0, 6); r.flags |= F_ERR2; }

    if (saturado(r.a1)) { r.flags |= F_SAT1; nSaturadas++; }
    if (saturado(r.a2)) r.flags |= F_SAT2;

    // ---- magnitud calibrada, solo para decidir estado ----
    const int16_t *a = (r.flags & F_ERR1) ? r.a2 : r.a1;
    const int16_t *g = (r.flags & F_ERR1) ? r.g2 : r.g1;
    float ax = (a[0] - axOff) / LSB_POR_G;
    float ay = (a[1] - ayOff) / LSB_POR_G;
    float az = (a[2] - azOff) / LSB_POR_G;
    float mag = sqrtf(ax * ax + ay * ay + az * az);
    float wmax = fmaxf(fmaxf(fabsf(g[0] - gxOff), fabsf(g[1] - gyOff)),
                       fabsf(g[2] - gzOff)) / LSB_POR_DPS;

    if (mag > gPico) gPico = mag;
    mediaA += alfa * (mag - mediaA);
    float dv = mag - mediaA;
    varA += alfa * (dv * dv - varA);
    vibRms = sqrtf(varA);

    // ---- barometro: 1 de cada 20 ticks, dentro de la holgura del tick ----
    if (okBME && ++tick >= TICKS_BARO) {
      tick = 0;
      float P = bme.readPressure() / 100.0f;
      tempC = bme.readTemperature();
      presHPa = P;

      // La humedad se lee 1 de cada 20 lecturas de baro (~1.25 Hz): cambia
      // lento y su transaccion I2C no cabe todos los ticks sin apretar el
      // presupuesto de 2000 us que ya consumen los dos MPU (720 us) y el
      // par presion+temperatura (~600 us).
      if (++tickHum >= 20) { tickHum = 0; humRel = bme.readHumidity(); }

      if (P0 == 0) {                       // referencia de rampa
        if (P > 300 && P < 1200) { sumP += P; nP++; }
        if (nP >= 50) P0 = (float)(sumP / nP);
      } else {
        // altitud sobre el nivel de lanzamiento (AGL), que es lo que pide la mision
        float h = 44330.0f * (1.0f - powf(P / P0, 0.1903f));
        uint32_t ms = millis();
        if (tAltPrev && ms > tAltPrev) {
          float vv = (h - altPrev) * 1000.0f / (ms - tAltPrev);
          vvBaro = 0.8f * vvBaro + 0.2f * vv;    // suaviza el ruido del baro
        }
        altPrev = h; tAltPrev = ms; altAGL = h;

        // historial a 5 Hz -> ventana real de 5 s para detectar aterrizaje
        if (ms - tHist >= 200) {
          tHist = ms;
          hist[iHist] = h;
          iHist = (iHist + 1) % N_HIST_ALT;
          if (nHist < N_HIST_ALT) nHist++;
        }
      }
    }

    float dAlt = 0;
    if (nHist == N_HIST_ALT) {
      float mn = hist[0], mx = hist[0];
      for (int i = 1; i < N_HIST_ALT; i++) { mn = fminf(mn, hist[i]); mx = fmaxf(mx, hist[i]); }
      dAlt = mx - mn;
    } else {
      dAlt = 1e6f;                         // sin ventana completa: no declarar aterrizaje
    }

    // ---- maquina de estados ----
    uint8_t e = estado;
    switch (e) {
      case PAD:
        cBoost = (mag > TH_BOOST_G) ? cBoost + 1 : 0;
        if (cBoost >= N_BOOST) { e = BOOST; cBoost = 0; }
        break;
      case BOOST:
        cCoast = (mag < TH_COAST_G) ? cCoast + 1 : 0;
        if (cCoast >= N_COAST) { e = COAST; cCoast = 0; }
        break;
      case COAST:
        // lo que llegue primero: el choque de eyeccion o el baro cayendo
        if (mag > TH_CHOQUE_G || vvBaro < TH_VV_DESC) e = DESCENSO;
        break;
      case DESCENSO:
        if (mag > 0.8f && mag < 1.2f && wmax < 10.0f && dAlt < 2.0f) {
          if (++cTierra >= N_TIERRA) e = ATERRIZADO;
        } else cTierra = 0;
        break;
      default: break;
    }
    estado = e;
    r.estado = e;

    // ---- al buffer; si no cabe, se marca el hueco en la siguiente ----
    // OJO: un StreamBuffer acepta escrituras PARCIALES. Si quedaran, digamos,
    // 20 B libres, xStreamBufferSend escribiria esos 20 B, devolveria 20 y el
    // registro quedaria partido: a partir de ahi TODO el binario queda corrido
    // 20 B y el decodificador pierde el vuelo completo. Y el buffer se llena
    // justo en los picos de latencia de la SD, o sea que pasaria seguro.
    // Por eso se consulta el espacio antes: si no cabe el registro entero, se
    // descarta entero. Es seguro porque hay un solo escritor y un solo lector,
    // asi que el espacio libre solo puede crecer entre la consulta y el envio.
    if (xStreamBufferSpacesAvailable(sb) >= sizeof(r)) {
      xStreamBufferSend(sb, &r, sizeof(r), 0);
    } else {
      nPerdidas++;
      huecoPendiente = true;
    }
    nMuestras++;
  }
}

// ===================== SD =====================

static uint8_t bloque[sizeof(CabBloque) + REG_POR_BLOQUE * sizeof(RegIMU)];

static void escribirBloque(uint16_t nReg) {
  if (!okSD || !fBin || nReg == 0) return;
  CabBloque *c = (CabBloque *)bloque;
  c->magic       = MAGIC_IGN1;
  c->n_bloque    = nBloque++;
  c->t_us        = ((RegIMU *)(bloque + sizeof(CabBloque)))->t_us;
  c->n_reg       = nReg;
  c->flags       = 0;
  c->n_perdidas  = nPerdidas;
  c->n_saturadas = nSaturadas;
  memset(c->reservado, 0, sizeof(c->reservado));
  size_t n = sizeof(CabBloque) + nReg * sizeof(RegIMU);
  if (fBin.write(bloque, n) != n) {
    Serial.println(F("[SD] fallo de escritura — se sigue volando con telemetria"));
    okSD = false;
  }
}

static int siguienteVuelo() {
  for (int i = 0; i < 1000; i++) {
    char p[24];
    snprintf(p, sizeof(p), "/vuelo%03d.bin", i);
    if (!SD.exists(p)) return i;
  }
  return 999;
}

// ===================== TAREA DE CASA (core 0) =====================

static void taskCasa(void *arg) {
  uint32_t tTelem = 0, tFlush = 0, tBloque = millis(), tBeep = 0, tCsv = 0, tPz = 0;
  uint32_t seq = 0;
  String csvBuf;
  csvBuf.reserve(2048);

  for (;;) {
    // ---- 1. vaciar el buffer a la SD ----
    // Se escribe lo que el buffer entrego de verdad, no lo que se pidio: asi un
    // bloque corto se registra con su n_reg correcto en vez de arrastrar basura
    // del bloque anterior.
    size_t disp = xStreamBufferBytesAvailable(sb);
    if (disp >= REG_POR_BLOQUE * sizeof(RegIMU)) {
      size_t got = xStreamBufferReceive(sb, bloque + sizeof(CabBloque),
                                        REG_POR_BLOQUE * sizeof(RegIMU), 0);
      escribirBloque(got / sizeof(RegIMU));
      tBloque = millis();
    } else if (disp >= sizeof(RegIMU) && millis() - tBloque > MS_BLOQUE_MAX) {
      uint16_t n = disp / sizeof(RegIMU);
      if (n > REG_POR_BLOQUE) n = REG_POR_BLOQUE;
      size_t got = xStreamBufferReceive(sb, bloque + sizeof(CabBloque),
                                        n * sizeof(RegIMU), 0);
      escribirBloque(got / sizeof(RegIMU));
      tBloque = millis();
    }

    // ---- 1b. cosecha piezoelectrica a 20 Hz ----
    // Va en esta tarea, NO en la de muestreo: una lectura de ADC del ESP32
    // toma decenas de us y el presupuesto de 2000 us del tick ya esta ocupado
    // por los dos MPU y el barometro. El voltaje del cap sube lento, asi que
    // 20 Hz sobra. analogReadMilliVolts usa la calibracion de fabrica del chip,
    // que es mucho mas fiel que escalar analogRead a mano.
    if (millis() - tPz >= MS_PIEZO) {
      tPz = millis();
      pz1V = analogReadMilliVolts(PZ1_ADC) / 1000.0f * PZ_DIV;
      pz2V = analogReadMilliVolts(PZ2_ADC) / 1000.0f * PZ_DIV;
    }

    // ---- 2. GPS: drenar el UART siempre ----
    while (Serial2.available()) gps.encode(Serial2.read());

    // ---- 3. CSV a 25 Hz con lo que publica la tarea de muestreo ----
    if (okSD && fCsv && millis() - tCsv >= 40) {
      tCsv = millis();
      char l[256];
      snprintf(l, sizeof(l),
               "%lu,%s,%.2f,%.2f,%.2f,%.2f,%.1f,%.2f,%.3f,%.3f,%.3f,%.6f,%.6f,%u,%.1f,%lu,%lu\n",
               (unsigned long)tCsv, NOMBRE_ESTADO[estado], altAGL, vvBaro,
               presHPa, tempC, humRel, gPico, vibRms, pz1V, pz2V,
               gps.location.lat(), gps.location.lng(),
               gps.satellites.value(), gps.altitude.meters(),
               (unsigned long)nPerdidas, (unsigned long)nSaturadas);
      csvBuf += l;
      if (csvBuf.length() > 1024) { fCsv.print(csvBuf); csvBuf = ""; }
    }

    // ---- 4. telemetria LoRa a 1 Hz ----
    if (okLoRa && millis() - tTelem >= MS_TELEM) {
      tTelem = millis();
      // "seq=" es obligatorio: RX_GroundStation.ino calcula la perdida con el.
      // Parametros LoRa por defecto (SF7/BW125) para que el receptor no cambie.
      LoRa.beginPacket();
      LoRa.printf("IGNIS seq=%lu st=%s alt=%.1f vv=%.1f gmax=%.2f vib=%.3f lat=%.5f lon=%.5f sats=%u",
                  (unsigned long)seq++, NOMBRE_ESTADO[estado], altAGL, vvBaro,
                  gPico, vibRms, gps.location.lat(), gps.location.lng(),
                  gps.satellites.value());
      LoRa.endPacket();
      gPico = 0.0f;                 // el pico se reporta "desde el ultimo paquete"
    }

    // ---- 5. sincronizar la SD ----
    if (okSD && millis() - tFlush >= MS_FLUSH) {
      tFlush = millis();
      if (csvBuf.length()) { fCsv.print(csvBuf); csvBuf = ""; }
      if (fBin) fBin.flush();
      if (fCsv) fCsv.flush();
    }

    // ---- 6. buzzer de localizacion y LED de estado ----
    if (estado == ATERRIZADO && millis() - tBeep >= 3000) {
      tBeep = millis();
      digitalWrite(BUZZER, HIGH);
      vTaskDelay(pdMS_TO_TICKS(200));
      digitalWrite(BUZZER, LOW);
    }
    digitalWrite(LED, (millis() / (estado == PAD ? 1000 : 200)) % 2);

    vTaskDelay(pdMS_TO_TICKS(2));
  }
}

// ===================== SETUP =====================

void setup() {
  Serial.begin(115200);
  delay(300);
  pinMode(LED, OUTPUT);
  pinMode(BUZZER, OUTPUT);
  digitalWrite(BUZZER, LOW);
  pinMode(MPU1_INT, INPUT);


  Serial.println(F("\n=== IGNIS-1 vuelo dinamica ==="));

  // ADC1 a 12 bits y atenuacion maxima: el divisor puede entregar hasta ~3 V
  // al pin cuando el cap se carga por encima de 6 V.
  analogReadResolution(12);
  analogSetPinAttenuation(PZ1_ADC, ADC_11db);
  analogSetPinAttenuation(PZ2_ADC, ADC_11db);

  Wire.begin(I2C_SDA, I2C_SCL, 400000);

  okMPU1 = mpuInit(ADDR_MPU1);
  okMPU2 = mpuInit(ADDR_MPU2);
  Serial.printf("[MPU 0x68] %s\n[MPU 0x69] %s\n",
                okMPU1 ? "OK" : "FALLO", okMPU2 ? "OK" : "FALLO");
  if (!okMPU1 && !okMPU2)
    Serial.println(F("*** SIN ACELEROMETROS — el vuelo no medira nada ***"));

  okBME = bme.begin(ADDR_BME) || bme.begin(0x77);
  if (okBME) {
    bme.setSampling(Adafruit_BME280::MODE_NORMAL,
                    Adafruit_BME280::SAMPLING_X2,    // temperatura
                    Adafruit_BME280::SAMPLING_X4,    // presion (la que importa)
                    Adafruit_BME280::SAMPLING_X1,    // humedad
                    Adafruit_BME280::FILTER_X2,
                    Adafruit_BME280::STANDBY_MS_0_5);
  }
  Serial.printf("[BME280] %s\n", okBME ? "OK" : "FALLO");

  if (okMPU1) calibrar();

  Serial2.setRxBufferSize(1024);   // 1 s de margen a 9600 baud
  Serial2.begin(9600, SERIAL_8N1, GPS_RX, GPS_TX);

  SPI.begin(SPI_SCK, SPI_MISO, SPI_MOSI);

  okSD = SD.begin(SD_CS, SPI, 20000000);
  Serial.printf("[microSD] %s\n", okSD ? "OK" : "FALLO");
  if (okSD) {
    int nv = siguienteVuelo();
    char pb[24], pc[24];
    snprintf(pb, sizeof(pb), "/vuelo%03d.bin", nv);
    snprintf(pc, sizeof(pc), "/vuelo%03d.csv", nv);
    fBin = SD.open(pb, FILE_WRITE);
    fCsv = SD.open(pc, FILE_WRITE);
    okSD = fBin && fCsv;
    Serial.printf("[microSD] vuelo %03d -> %s\n", nv, okSD ? "abierto" : "FALLO al abrir");
    if (okSD) {
      // cabecera autocontenida: el analisis no necesita saber nada mas
      fCsv.printf("# IGNIS-1 dinamica | fs=%d Hz | accel=+-16g %.1f LSB/g | gyro=+-2000dps %.1f LSB/dps\n",
                  F_MUESTREO, LSB_POR_G, LSB_POR_DPS);
      fCsv.printf("# calibrado=%d offsets_LSB a=%.1f,%.1f,%.1f g=%.1f,%.1f,%.1f\n",
                  calibrado ? 1 : 0, axOff, ayOff, azOff, gxOff, gyOff, gzOff);
      fCsv.printf("# mpu1=%d mpu2=%d bme=%d reg=32B bloque=%dreg magic=IGN1 alt=AGL\n",
                  okMPU1, okMPU2, okBME, REG_POR_BLOQUE);
      fCsv.printf("# piezo: C_med=%.1fuF divisor=%.1fx tau_ef=%.0fs (ambos MEDIDOS)"
                  "  E_alm=0.5*C_med*V^2 = energia almacenada en el cap (cota inf de E_gen)\n",
                  PZ_C_MED * 1e6f, PZ_DIV, PZ_TAU_EF);
      fCsv.println("t_ms,estado,alt_m,vv_ms,P_hPa,T_C,HR_pct,gmax_g,vib_g,pz1_V,pz2_V,lat,lon,sats,gps_alt_m,perdidas,saturadas");
    }
  }

  LoRa.setPins(LORA_CS, LORA_RST, LORA_DIO0);
  okLoRa = LoRa.begin(LORA_FREQ);
  if (okLoRa) LoRa.setSyncWord(LORA_SYNC);
  Serial.printf("[LoRa] %s\n", okLoRa ? "OK" : "FALLO");

  sb = xStreamBufferCreate(BUF_BYTES, sizeof(RegIMU));
  if (!sb) { Serial.println(F("*** sin RAM para el buffer ***")); while (true) delay(1000); }

  xTaskCreatePinnedToCore(taskMuestreo, "muestreo", 4096, NULL, 20, &hMuestreo, 1);
  xTaskCreatePinnedToCore(taskCasa,     "casa",     8192, NULL,  5, NULL,       0);

  attachInterrupt(digitalPinToInterrupt(MPU1_INT), isrInt1, RISING);

  esp_timer_create_args_t ta = {};
  ta.callback = &cbTimer;
  ta.name = "muestreo";
  esp_timer_handle_t th;
  esp_timer_create(&ta, &th);
  esp_timer_start_periodic(th, PERIODO_US);

  for (int i = 0; i < 2; i++) {      // doble beep = listo y registrando
    digitalWrite(BUZZER, HIGH); delay(70); digitalWrite(BUZZER, LOW); delay(70);
  }
  Serial.println(F("registrando.\n"));
}

// ===================== DIAGNOSTICO EN SERIAL =====================

void loop() {
  static uint32_t mPrev = 0, i1Prev = 0;
  delay(2000);
  uint32_t m = nMuestras, i1 = nInt1;
  float fs   = (m - mPrev) / 2.0f;
  float fInt = (i1 - i1Prev) / 2.0f;
  mPrev = m; i1Prev = i1;

  // fs es lo que logra el ESP32; fInt es lo que produce el MPU con su propio
  // reloj. Si difieren mucho, el cuello de botella es el I2C o la tarea.
  // Los mJ del piezo son E_alm (energia almacenada en el cap ahora mismo), no la
  // cosechada ni la acumulada: sirven para ver el shake test en vivo. El numero
  // bueno sale del analisis en tierra, que ademas integra la fuga.
  Serial.printf("[%s] fs=%.0f int1=%.0f Hz | buf=%u/%d | perdidas=%lu sat=%lu | alt=%.1f vv=%.1f vib=%.3f | pz=%.2f/%.2f V (E_alm %.2f/%.2f mJ) | bloques=%lu\n",
                NOMBRE_ESTADO[estado], fs, fInt,
                (unsigned)(BUF_BYTES - xStreamBufferSpacesAvailable(sb)), BUF_BYTES,
                (unsigned long)nPerdidas, (unsigned long)nSaturadas,
                altAGL, vvBaro, vibRms,
                pz1V, pz2V,
                0.5f * PZ_C_MED * pz1V * pz1V * 1000.0f,
                0.5f * PZ_C_MED * pz2V * pz2V * 1000.0f,
                (unsigned long)nBloque);
}
