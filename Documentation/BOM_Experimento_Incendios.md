# BOM — Experimento de detección de incendios (versión original)

**Estado del diseño:** commit `d6cb49a`, tal como estaba al inicio del 2026-07-28.
**Misión:** detectar condiciones que llevan a incendios forestales (T/HR/P + gas + índice de fuego).
**Arquitectura:** 2 placas de 58 × 100 mm apiladas a 11 mm, unidas por el bus J50 (2×06).

> Extraído de los esquemáticos con `kicad-cli sch export bom`, no escrito a mano.
> **Este BOM es de referencia histórica** — el experimento vigente es
> [`BOM_Experimento_Dinamica.md`](BOM_Experimento_Dinamica.md).

> **Los costos son órdenes de magnitud para presupuestar, no cotizaciones.**
> Confirmar con el proveedor (Mercado Libre / AG Electrónica / Steren) antes de comprar.

---

## 1. Módulos y componentes activos

| # | Ref | Componente | Cant | Placa | ¿Se tiene? | Costo aprox. (MXN) |
|---|---|---|---|---|---|---|
| 1 | U10 | ESP32-WROOM-32E DevKit 40p (USB-C) | 1 | A | ✅ | 180 |
| 2 | U30 | LoRa RFM95W SX1276 433 MHz | 1 | A | ❌ | 250 |
| 3 | J30 | Conector SMA vertical + antena 433 MHz | 1 | A | ❌ | 150 |
| 4 | U31 | Módulo microSD SPI + tarjeta 8–16 GB | 1 | A | ❌ | 150 |
| 5 | U2 | TPS63020 buck-boost 3.3 V (salida fija) | 1 | A | ✅ | 190 |
| 6 | U3 | MT3608 boost 5 V (ajustable) | 1 | B | ✅ | 60 |
| 7 | U40 | TP4056 HW-373 (cargador LiPo 1S) | 1 | B | ✅ | 45 |
| 8 | U20 | BME280 (temperatura / humedad / presión) | 1 | B | ✅ | 130 |
| 9 | U21 | MPU6050 GY-521 (IMU) | 1 | B | ✅ | 70 |
| 10 | **U22** | **MQ-135 (sensor de gas) — instrumento principal** | 1 | B | ✅ | 90 |
| 11 | U24 | GPS NEO-6M (GY-GPS6MV2) + antena | 1 | B | ✅ | 220 |
| 12 | BZ1 | Buzzer activo 3 V | 1 | A | ✅ | 25 |

## 2. Pasivos SMD

| Ref | Valor | Encapsulado | Dieléctrico | Cant | Placa |
|---|---|---|---|---|---|
| C11, C30, C31, C20 | 100 nF | 0805 | cerámico X7R | 4 | A(3) B(1) |
| C2, C5, C10, C32 | 100 µF | 1210 | cerámico X5R | 4 | A |
| C1 | 22 µF | 1206 | cerámico X5R | 1 | A |
| **C4, C40** | **220 µF** | **EIA-7343 (`CP_EIA-7343-31_Kemet-D`)** | **tantalio** | **2** | B |
| R10, R12 | 1 kΩ | 0805 | — | 2 | A |
| R11 | 330 Ω | 0805 | — | 1 | A |
| R20, R21 | 4.7 kΩ (pull-ups I²C) | 0805 | — | 2 | B |
| **R22** | **10 kΩ** (divisor MQ-135) | 0805 | — | 1 | B |
| **R23** | **15 kΩ** (divisor MQ-135) | 0805 | — | 1 | B |

Kit surtido de SMD 0805: ~150 MXN. Tantalios 220 µF: ~40 MXN c/u.

**Todos los caps son cerámicos MLCC excepto C4/C40 (tantalio).** Los MLCC de 100 µF sufren
**DC-bias derating** (~50–60 % del nominal a 3.3 V): comprarlos con ≥16 V de tensión nominal
mejora la capacitancia efectiva.

## 3. Discretos

| Ref | Componente | Cant |
|---|---|---|
| D2 | LED 3 mm verde (power) | 1 |
| D3 | LED 3 mm azul (status) | 1 |
| D4 | Diodo 1N4148 (flyback del buzzer) | 1 |
| Q1 | Transistor 2N3904 TO-92 (driver del buzzer) | 1 |

Ya se tienen (2× 2N3904 y 4× 1N4148 en existencia).

## 4. Conectores y electromecánica

| Ref | Componente | Cant | Notas |
|---|---|---|---|
| J50 | Header 2×06 2.54 mm **macho** (placa A) | 1 | bus inter-placa |
| J50 | Header 2×06 2.54 mm **hembra** (placa B) | 1 | par del anterior, define los 11 mm |
| J1 | Conector JST-PH 2.0 mm 2 pines | 1 | batería |
| J2 | Header 1×02 (pin RBF) | 1 | requisito de seguridad LASC |
| SW1 | Switch deslizable SS12D00 | 1 | interruptor principal |
| Tira hembra 1×20 de 2.54 mm (zócalo del ESP32) | 2 | el DevKit se enchufa, no se suelda |

## 5. Energía

| Componente | Cant | ¿Se tiene? | Notas |
|---|---|---|---|
| LiPo 1S 3.7 V 1000 mAh con PCM | 1 | ✅ | ⚠️ **el MQ-135 consume ~150 mA solo de calefactor** |

Consumo promedio estimado: **~320 mA** → ~3 h con 1000 mAh.

## 6. Estación terrena (en tierra, no vuela)

El CanSat transmite por LoRa, así que hace falta **un receptor en tierra**. Firmware:
`Firmware/RX_GroundStation/RX_GroundStation.ino`.

Sin esta estación **no hay entregable de misión secundaria**: el RSSI y la pérdida de paquetes
contra altitud se miden aquí, no a bordo.

| Componente | Cant | ¿Se tiene? | Costo aprox. (MXN) |
|---|---|---|---|
| ESP32 DevKit (segunda unidad) | 1 | ❌ | 180 |
| LoRa RFM95W 433 MHz (segunda unidad) | 1 | ❌ | 250 |
| Antena 433 MHz con conector SMA | 1 | ❌ | 150 |
| Cable USB y laptop | 1 | ✅ | — |
| Power bank USB 5 V (opcional) | 1 | — | 250 |
| Antena Yagi 433 MHz direccional (opcional) | 1 | — | 600 |

**Subtotal estación terrena: ~580 MXN** (sin los opcionales).

> **Es la misma estación para cualquiera de los dos experimentos** — no se duplica el gasto.

> **Ojo al comprar:** los módulos LoRa vienen en 433 MHz y en 868/915 MHz, y **no se hablan
> entre sí**. Ambos (vuelo y tierra) deben ser **433 MHz**.

## 7. Mecánica

| Componente | Cant | Costo aprox. |
|---|---|---|
| PCB 58 × 100 mm, 2 capas, FR4 1.6 mm (fabricación) | 2 | 600 (lote mínimo de 5) |
| Separadores M2.5 × 11 mm | 4 | 60 |
| Tornillos y tuercas M2.5 | 8 | 40 |

## 8. Total aproximado

| Concepto | MXN |
|---|---|
| Pendiente de comprar — a bordo (LoRa + SMA/antena + microSD) | **~550** |
| Pendiente de comprar — estación terrena | **~580** |
| Ya en existencia (valor de reposición) | ~1 010 |
| Pasivos, discretos, conectores y zócalo | ~340 |
| Fabricación de PCB y mecánica | ~700 |
| **Total del proyecto** | **~3 180** |

---

## 9. Por qué se abandonó este experimento

El MQ-135 es un sensor **químico y lento**, incompatible con el perfil de vuelo:

- Requiere **burn-in de 24–48 h** y estabilización de minutos; el vuelo dura ~3 minutos.
- Tiempo de respuesta de decenas de segundos: a 5–7 m/s de descenso, un dato "de 800 m"
  promedia en realidad cientos de metros de caída.
- La lectura queda dominada por viento y humedad, no por la concentración de gas.

Es el mismo motivo por el que el equipo ya había descartado el sensor de material particulado
(decisión D2 del 2026-06-23: "dato pobre en caída libre").

**Reemplazo:** ver [`BOM_Experimento_Dinamica.md`](BOM_Experimento_Dinamica.md) y
[`Experimento_Dinamica_Vuelo.md`](Experimento_Dinamica_Vuelo.md).
