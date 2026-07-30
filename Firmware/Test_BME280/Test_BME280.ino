/*
 * IGNIS-1 — Identificacion del sensor barometrico
 * =====================================================================
 * Responde una sola pregunta: el modulo comprado, que dice "BME/BMP280"
 * en la serigrafia, ¿lleva un BME280 o un BMP280?
 *
 * POR QUE IMPORTA
 *   El BMP280 NO mide humedad. LASC SCSM Ed7 R02, SAT 1.1.2 exige que la
 *   mision recolecte al menos temperatura, humedad y presion del aire.
 *   Y ademas Adafruit_BME280::begin() valida el ID del chip y devuelve
 *   false si no coincide, asi que con un BMP280 no se pierde solo la
 *   humedad: se pierden presion, temperatura y el altimetro completo, y
 *   con el la maquina de estados del vuelo.
 *
 *   La placa GY-BMEP es la misma para las dos variantes, asi que la
 *   serigrafia no distingue. El registro 0xD0 si.
 *
 * NO usa la libreria Adafruit a proposito: un begin() que falla no dice
 * si el problema es la direccion, el cableado o el chip. Aqui se lee el
 * bus a mano y se reporta cada cosa por separado.
 *
 * CABLEADO (modulo de 4 pines)
 *   VIN -> 3V3     GND -> GND     SCL -> GPIO32     SDA -> GPIO33
 *   Son los mismos pines del firmware de vuelo, para probar la
 *   configuracion real y no otra.
 *
 * COMPILAR / SUBIR
 *   arduino-cli compile --fqbn esp32:esp32:esp32 Firmware/Test_BME280/
 *   arduino-cli upload -p /dev/ttyUSB0 --fqbn esp32:esp32:esp32 Firmware/Test_BME280/
 */

#include <Wire.h>

#define I2C_SDA 33
#define I2C_SCL 32
#define REG_CHIP_ID 0xD0

// IDs conocidos de la familia Bosch
struct Chip { uint8_t id; const char *nombre; bool sirve; };
static const Chip CHIPS[] = {
  { 0x60, "BME280  (presion + temperatura + HUMEDAD)", true  },
  { 0x58, "BMP280  (presion + temperatura, SIN humedad)", false },
  { 0x57, "BMP280 muestra de ingenieria", false },
  { 0x56, "BMP280 muestra de ingenieria", false },
  { 0x55, "BMP180", false },
  { 0x61, "BME680", false },
  { 0x50, "BMP388", false },
};

static bool leerReg(uint8_t addr, uint8_t reg, uint8_t &valor) {
  Wire.beginTransmission(addr);
  Wire.write(reg);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom((int)addr, 1) != 1) return false;
  valor = Wire.read();
  return true;
}

void setup() {
  Serial.begin(115200);
  delay(500);
  Wire.begin(I2C_SDA, I2C_SCL, 400000);

  Serial.println("\n=== IGNIS-1 — identificacion del barometro ===");
  Serial.printf("Bus I2C en SDA=%d SCL=%d a 400 kHz\n\n", I2C_SDA, I2C_SCL);

  // 1. Barrido del bus. Si no aparece nada, el problema es cableado o
  //    alimentacion, no el chip: conviene saberlo antes de culpar al sensor.
  Serial.println("--- Dispositivos en el bus ---");
  int n = 0;
  for (uint8_t a = 1; a < 127; a++) {
    Wire.beginTransmission(a);
    if (Wire.endTransmission() == 0) {
      Serial.printf("  0x%02X", a);
      if (a == 0x76 || a == 0x77) Serial.print("  <- barometro");
      if (a == 0x68 || a == 0x69) Serial.print("  <- MPU6050");
      Serial.println();
      n++;
    }
  }
  if (n == 0) {
    Serial.println("  NINGUNO.");
    Serial.println("\n  El bus esta mudo. Revisar en este orden:");
    Serial.println("   1. VIN a 3V3 y GND comun");
    Serial.println("   2. SDA y SCL sin cruzar");
    Serial.println("   3. Pull-ups: medir SDA-SCL sin alimentar, debe dar kilohms");
    return;
  }

  // 2. El chip ID, que es la pregunta de verdad.
  Serial.println("\n--- Identificacion (registro 0xD0) ---");
  bool hallado = false;
  for (uint8_t addr : { (uint8_t)0x76, (uint8_t)0x77 }) {
    uint8_t id;
    if (!leerReg(addr, REG_CHIP_ID, id)) continue;
    hallado = true;
    Serial.printf("\n  Direccion 0x%02X  ->  chip ID 0x%02X\n", addr, id);

    const Chip *c = nullptr;
    for (const Chip &x : CHIPS) if (x.id == id) { c = &x; break; }

    if (!c) {
      Serial.println("  ID DESCONOCIDO. No es un sensor Bosch de esta familia.");
      Serial.println("  VEREDICTO: no sirve. Conseguir otro modulo.");
    } else if (c->sirve) {
      Serial.printf("  %s\n", c->nombre);
      Serial.println("  VEREDICTO: CORRECTO. Cumple SAT 1.1.2. Compuerta cerrada.");
      Serial.printf("  Anotar la direccion real: 0x%02X\n", addr);
    } else {
      Serial.printf("  %s\n", c->nombre);
      Serial.println("  VEREDICTO: NO SIRVE.");
      Serial.println("  Sin humedad se incumple SAT 1.1.2, y ademas");
      Serial.println("  Adafruit_BME280::begin() lo rechaza -> se pierden tambien");
      Serial.println("  presion, temperatura y el altimetro del vuelo.");
      Serial.println("  Conseguir un BME280 genuino ANTES de fabricar.");
    }
  }
  if (!hallado)
    Serial.println("\n  Hay dispositivos en el bus pero ninguno en 0x76 ni 0x77.");
}

void loop() {}
