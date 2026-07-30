/*
 * IGNIS-1 — Compuerta del GPS: ¿consigue fix real alimentado a 3.3 V?
 * =====================================================================
 * El bring-up anterior solo verifico que el NEO-6M emitiera tramas NMEA,
 * sin antena y sin fix. Eso NO prueba nada util: un modulo sin senal
 * tambien emite tramas, solo que vacias.
 *
 * Y la pregunta cambio: al eliminarse el MT3608 desaparecio el riel de
 * +5 V, asi que el GPS ahora cuelga de +3V3. El GY-GPS6MV2 trae un LDO
 * propio pensado para entrada de 5 V; a 3.3 V le queda margen de caida
 * casi nulo, y el NEO-6M consume rafagas de ~67 mA mientras adquiere.
 * Si el modulo se cae de tension justo en la adquisicion, el sintoma es
 * "nunca fija" — indistinguible de mala recepcion si no se mide.
 *
 * ESTE SKETCH SEPARA LOS MODOS DE FALLA, que es lo que importa:
 *   sin caracteres            -> cableado o baudaje
 *   caracteres con basura     -> baudaje equivocado
 *   tramas OK, 0 satelites    -> antena desconectada o sin cielo
 *   satelites a la vista, sin -> falta cielo o falta tiempo (mirar SNR)
 *     fix
 *   fix                       -> COMPUERTA CERRADA, con su TTFF
 *
 * CABLEADO (los mismos pines del firmware de vuelo)
 *   GPS VCC -> 3V3      <- el punto de la prueba: 3.3 V, NO 5 V
 *   GPS GND -> GND
 *   GPS TX  -> GPIO16   (RX2 del ESP32)
 *   GPS RX  -> GPIO17   (TX2 del ESP32)
 *   Antena de parche conectada al u.FL. Sin antena NO hay fix nunca.
 *
 * COMPILAR / SUBIR
 *   arduino-cli compile --fqbn esp32:esp32:esp32 Firmware/Test_GPS/
 *   arduino-cli upload -p /dev/ttyUSB0 --fqbn esp32:esp32:esp32 Firmware/Test_GPS/
 */

#include <TinyGPSPlus.h>

#define GPS_RX 16          // ESP32 recibe aqui la TX del GPS
#define GPS_TX 17
#define GPS_BAUD 9600
#define MS_REPORTE 2000

TinyGPSPlus gps;

// Satelites A LA VISTA (campo 3 de GPGSV). Distinto de los USADOS que
// reporta GGA: ver satelites sin poder usarlos es exactamente el sintoma
// de poca senal, y es lo que separa "no hay cielo" de "no hay antena".
TinyGPSCustom satsVista(gps, "GPGSV", 3);
// SNR de los primeros cuatro satelites de cada mensaje GSV, en dB-Hz.
TinyGPSCustom snr0(gps, "GPGSV", 7);
TinyGPSCustom snr1(gps, "GPGSV", 11);
TinyGPSCustom snr2(gps, "GPGSV", 15);
TinyGPSCustom snr3(gps, "GPGSV", 19);

static uint32_t t0, tUltimo = 0;
static uint32_t nChars = 0;
static bool huboFix = false;
static int snrMax = 0;

static void acumulaSNR() {
  TinyGPSCustom *c[] = { &snr0, &snr1, &snr2, &snr3 };
  for (auto *x : c)
    if (x->isUpdated() && x->value()[0]) {
      int v = atoi(x->value());
      if (v > snrMax) snrMax = v;
    }
}

void setup() {
  Serial.begin(115200);
  Serial2.begin(GPS_BAUD, SERIAL_8N1, GPS_RX, GPS_TX);
  delay(300);
  t0 = millis();

  Serial.println("\n=== IGNIS-1 — compuerta del GPS a 3.3 V ===");
  Serial.printf("UART2 a %d baud en RX=%d TX=%d\n", GPS_BAUD, GPS_RX, GPS_TX);
  Serial.println("Alimentar el modulo a 3V3, NO a 5 V: eso es lo que se prueba.\n");
  Serial.println("Arranque en frio con cielo despejado: 30-60 s tipico.");
  Serial.println("Tras una ventana puede tardar varios minutos o no fijar nunca.\n");
  Serial.println("  t      chars  err  vista  usados  SNRmax  HDOP  pos  estado");
  Serial.println("  -----  -----  ---  -----  ------  ------  ----  ---  ------");
}

void loop() {
  while (Serial2.available()) {
    gps.encode(Serial2.read());
    nChars++;
  }
  acumulaSNR();

  // Primer fix: es el resultado de la prueba, se reporta aparte y completo.
  // El umbral es "posicion valida", no ">= 4 satelites": con 3 el receptor
  // puede dar un fix 2D valido -asumiendo altitud- y exigir 4 lo ocultaria.
  // La distincion 2D/3D se anota abajo, porque el experimento quiere altitud.
  //
  // Se exige TAMBIEN satelites y HDOP validos: la posicion llega en RMC y el
  // conteo de satelites en GGA, que son tramas distintas. Anunciar con solo
  // RMC imprimia "usados 0, HDOP 99.9" junto al fix y clasificaba mal 3D
  // como 2D. Esperar a que ambas hayan pasado cuesta a lo sumo un segundo.
  if (!huboFix && gps.location.isValid() && gps.location.age() < 5000
      && gps.satellites.isValid() && gps.hdop.isValid()) {
    huboFix = true;
    float ttff = (millis() - t0) / 1000.0f;
    bool tresD = gps.satellites.value() >= 4;
    Serial.println("\n  ***********************************************");
    Serial.printf("  *** FIX %s CONSEGUIDO — %.1f s desde el arranque\n", tresD ? "3D" : "2D", ttff);
    // OJO: esto NO es un TTFF de arranque en frio salvo que el modulo haya
    // estado sin alimentacion -incluida su bateria de respaldo- varias horas.
    // Resetear solo el ESP32 deja al GPS con sus efemerides: es un hot start
    // y da cifras de fraccion de segundo que no significan nada.
    if (ttff < 5.0f)
      Serial.println("  *** (hot start: el modulo ya tenia fix. No es un TTFF real.)");
    if (!tresD)
      Serial.println("  *** OJO: 2D con 3 satelites. La ALTITUD no es confiable;\n"
                     "  ***      hacen falta 4 para 3D. El altimetro de vuelo es\n"
                     "  ***      barometrico, asi que para la mision basta, pero\n"
                     "  ***      la compuerta pide 3D: buscar mas cielo.");
    Serial.printf("  *** lat %.6f  lon %.6f\n", gps.location.lat(), gps.location.lng());
    if (gps.altitude.isValid()) Serial.printf("  *** altitud %.1f m\n", gps.altitude.meters());
    Serial.printf("  *** satelites usados %u   HDOP %.1f\n",
                  gps.satellites.value(), gps.hdop.isValid() ? gps.hdop.hdop() : 99.9);
    Serial.println("  *** VEREDICTO: el GPS fija a 3.3 V. Compuerta cerrada.");
    Serial.println("  ***********************************************\n");
  }

  if (millis() - tUltimo < MS_REPORTE) return;
  tUltimo = millis();

  uint32_t t = (millis() - t0) / 1000;
  int vista = satsVista.isValid() && satsVista.value()[0] ? atoi(satsVista.value()) : 0;
  uint32_t usados = gps.satellites.isValid() ? gps.satellites.value() : 0;
  uint32_t err = gps.failedChecksum();

  const char *estado;
  if (nChars == 0)                estado = "SIN DATOS -> revisar cableado";
  else if (err > 10 && err > gps.passedChecksum()) estado = "BASURA -> baudaje equivocado";
  else if (huboFix)               estado = "FIX";
  else if (vista == 0)            estado = "sin satelites -> antena o cielo";
  else if (usados < 4)            estado = "adquiriendo...";
  else                            estado = "casi";

  bool pos = gps.location.isValid() && gps.location.age() < 5000;
  Serial.printf("  %4us  %5u  %3u  %5d  %6u  %6d  %4.1f  %3s  %s\n",
                t, nChars, err, vista, usados, snrMax,
                gps.hdop.isValid() ? gps.hdop.hdop() : 99.9,
                pos ? "SI" : "-", estado);

  // Diagnosticos que solo tienen sentido una vez, en el momento justo.
  if (t == 30 && nChars == 0) {
    Serial.println("\n  30 s sin un solo caracter. El modulo no esta hablando.");
    Serial.println("   1. VCC a 3V3 y GND comun");
    Serial.println("   2. TX del GPS a GPIO16 (NO cruzar: TX->RX)");
    Serial.println("   3. LED del modulo: parpadea 1 Hz solo CON fix; apagado no");
    Serial.println("      significa averiado\n");
  }
  if (t == 120 && !huboFix && vista > 0) {
    Serial.println("\n  2 min viendo satelites pero sin fijar.");
    Serial.printf("  SNR maximo %d dB-Hz. Se necesitan ~35 para usar un satelite,\n", snrMax);
    Serial.println("  y hacen falta 4 satelites a la vez.");
    Serial.println("  -> Sacar la antena por la ventana, con vista de cielo abierto.");
    Serial.println("     El vidrio y el techo atenuan; cerca del marco no basta.\n");
  }
  if (t == 300 && !huboFix && vista == 0) {
    Serial.println("\n  5 min sin ver un solo satelite.");
    Serial.println("  Eso ya no es falta de cielo: revisar que la antena este");
    Serial.println("  conectada al u.FL y haga clic. Sin antena no fija nunca.\n");
  }
}
