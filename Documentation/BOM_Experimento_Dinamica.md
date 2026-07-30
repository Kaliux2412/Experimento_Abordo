# BOM — Experimento de caracterización dinámica del vuelo (v2, vigente)

**Fecha:** 2026-07-28 · **Experimento:** [`Experimento_Dinamica_Vuelo.md`](Experimento_Dinamica_Vuelo.md)
**Hardware:** [`Rediseno_v2_Dinamica.md`](../KiCad/IGNIS-1/docs/Rediseno_v2_Dinamica.md)
**Firmware:** `Firmware/Vuelo_Dinamica/`
**Arquitectura:** 2 placas de 58 × 100 mm apiladas a 11 mm, bus J50 (2×06), batería en el núcleo.

> Extraído de los esquemáticos con `kicad-cli sch export bom`, no escrito a mano.
> Reemplaza a [`BOM_Experimento_Incendios.md`](BOM_Experimento_Incendios.md).

> **Los costos son órdenes de magnitud para presupuestar, no cotizaciones.**
> Confirmar con el proveedor (Mercado Libre / AG Electrónica / Steren) antes de comprar.

---

## 1. LO QUE HAY QUE COMPRAR — ruta crítica

Pedir **el día 1**: el LoRa y la microSD están pendientes desde junio y bloquean las pruebas.

| Prioridad | Componente | Cant | Costo aprox. (MXN) | Por qué |
|---|---|---|---|---|
| 🔴 | Módulo microSD SPI + tarjeta 8–16 GB clase 10 | 1 | 150 | sin esto no hay registro de datos |
| 🔴 | LoRa RFM95W SX1276 **— NO COMPRAR AÚN, ver aviso abajo** | 1 | 250 | telemetría + misión secundaria (RSSI) |
| 🔴 | Conector SMA vertical + antena 433 MHz | 1 | 150 | par del anterior |
| 🟠 | **MPU6050 GY-521 (segunda unidad)** | 1 | 70 | redundancia del instrumento principal |
| ⬜ | ~~LiPo 1S 500 mAh~~ **CANCELADO** — se usa la de 1000 mAh que ya se tiene | 0 | 0 | 500 mAh da 2.9 h y **ECS 9.1.3 exige ≥4 h** |
| 🟠 | **Separadores M2.5 × 11 mm metálicos** (latón/aluminio) | 6 | 90 | rigidez — **no de nylon** |
| 🔴 | **Lámina RÍGIDA de FR4 o policarbonato de 1 mm** | 1 | 80 | seguridad de la batería (**obligatorio**, GEN 4.2.2) |
| 🟠 | **Soldadura SIN PLOMO** (Sn99/Ag0.3/Cu0.7 o similar) | 1 | 250 | **STR 8.2.4 prohíbe el plomo explícitamente** |
| 🟢 | Resistencia 100 kΩ 1/4 W THT (R30, pull-up del RBF) | 1 | 2 | invierte la lógica del RBF (ECS 9.1.6) |
| 🟢 | **H3LIS331DL** (±400 g, I²C) | 1 | 350 | mide el pico de eyección; el MPU satura a ±16 g |

**Subtotal mínimo para volar: ~1 100 MXN** (sin el H3LIS331DL).

> ## ⛔ ANTES DE COMPRAR LOS RADIOS — frecuencia
> **ECS 9.2.4 y 9.2.5** exigen que la frecuencia sea legal en EE.UU. o Brasil y que **la asignación
> se coordine con los organizadores de LASC**. Todo el diseño asume **433 MHz**, que es la banda ISM
> de la **Región 1 (Europa)**; en América la banda ISM estándar es **902–928 MHz**.
>
> Los módulos de 433 y de 915 MHz **no se hablan entre sí**, y hay que comprar dos (vuelo + tierra).
> **Confirmar la frecuencia asignada con LASC antes de pagar**, o el par completo se vuelve basura.
> `LORA_FREQ` en el firmware es un `#define`, así que del lado del software el cambio es de una línea.

> **Por qué separadores metálicos:** el nylon fluye bajo vibración y amortigua justo lo que el
> experimento quiere medir. Ver Rediseño v2, sección 1.2.

> **Por qué la de 1000 mAh y NO la de 500 mAh** (corregido 2026-07-29): con 170 mA promedio,
> 500 mAh dan 2.9 h y **ECS 9.1.3 / GEN 4.3.1 exigen mínimo 4 horas de autonomía**. La de 1000 mAh
> da 5.9 h y ya se tiene. El ahorro de 10 g además era contraproducente: el form factor 1C tiene
> **masa mínima de 200 g** (CAN 6.1.2), así que sobra masa. Único requisito: ≤6 mm de espesor.

## 2. Módulos y componentes activos (BOM completo)

| # | Ref | Componente | Cant | Placa | ¿Se tiene? |
|---|---|---|---|---|---|
| 1 | U10 | ESP32-WROOM-32E DevKit 40p (USB-C) | 1 | A | ✅ |
| 2 | U30 | LoRa RFM95W SX1276 433 MHz | 1 | A | ❌ |
| 3 | J30 | Conector SMA vertical + antena 433 MHz | 1 | A | ❌ |
| 4 | U31 | Módulo microSD SPI + tarjeta | 1 | A | ❌ |
| 5 | U2 | TPS63020 buck-boost 3.3 V | 1 | A | ✅ |
| 6 | U40 | TP4056 HW-373 (cargador LiPo 1S) | 1 | B | ✅ |
| 7 | U20 | BME280 (presión → altímetro) | 1 | B | ✅ |
| 8 | **U21** | **MPU6050 GY-521 — instrumento principal (0x68)** | 1 | B | ✅ |
| 9 | **U25** | **MPU6050 GY-521 — segundo (0x69)** | 1 | B | ❌ |
| 10 | U24 | GPS NEO-6M (GY-GPS6MV2) + antena | 1 | B | ✅ |
| 11 | BZ1 | Buzzer activo 3 V | 1 | A | ✅ |

**Ya no se usan** (quedan de repuesto): MQ-135, MT3608 boost 5 V, tantalios de 220 µF,
resistencias de 10 k y 15 k del divisor.

## 3. Pasivos — **todos THT** (2026-07-29)

Los SMD se volvieron difíciles de conseguir localmente, así que **el diseño ya no tiene ni un
solo componente SMD**: todo se compra en cualquier tienda de electrónica.

| Ref | Valor | Encapsulado THT | Cant | Placa |
|---|---|---|---|---|
| C11, C30, C31 | 100 nF | disco cerámico, paso 5.08 mm (`C_Disc_D5.0mm_W2.5mm_P5.00mm`) | 3 | A |
| C2, C5, C32 | **100 µF / 16 V electrolítico** | radial D5–6.3 mm, paso 2.5 mm (`CP_Radial_D6.3mm_P2.50mm`) | 3 | A |
| C41 | **100 µF / 16 V electrolítico** (bulk de +3V3 junto a J50) | ídem | 1 | B |
| R10, R12 | 1 kΩ | axial 1/4 W, paso 7.62 mm | 2 | A |
| R11 | 330 Ω | axial 1/4 W | 1 | A |
| **R30** | **100 kΩ — pull-up de EN, invierte la lógica del RBF** | axial 1/4 W | 1 | A |
| ~~R20, R21~~ | 4.7 kΩ pull-ups I²C | axial 1/4 W — **DNP** | 0 | B |

Costo total de pasivos: **~60 MXN** (antes ~150 de kit SMD).

### Por qué la conversión a THT no degrada nada

1. **Ningún capacitor del diseño está dentro de un lazo de conmutación.** Los cuatro son bulk o
   desacople riel→GND. Ninguno fija una constante de tiempo ni entra en una realimentación.
2. **U2 es un *módulo* TPS63020**, no el chip desnudo: sus cerámicos de entrada y salida —los
   que sí son críticos para la estabilidad— **viven en la placa del módulo, junto al IC**, y no
   se tocan. Lo que hay en nuestra placa es bulk adicional.
3. Un electrolítico **en paralelo** con esos cerámicos solo agrega amortiguamiento; no puede
   desestabilizar el lazo. La regla de "no electrolíticos en un conmutador" aplica al Cin/Cout
   primario, que aquí no es nuestro.
4. **El desacople de alta frecuencia sigue siendo cerámico** (los 3 discos de 100 nF, uno por
   entrada de alimentación de módulo). El electrolítico cubre el transitorio lento (ms), el
   disco cubre el flanco rápido.
5. **Se gana capacitancia real.** El electrolítico no tiene DC-bias derating: 100 µF son 100 µF,
   mientras que el MLCC 1210 de 100 µF entregaba ~55 µF a 3.3 V. Los 3 electrolíticos que quedan
   dan **más** capacitancia real que los 4 MLCC que había.
6. **Caída bajo pulso de TX de LoRa** (escalón de 120 mA): con ESR ~1 Ω del electrolítico son
   ~120 mV de caída, sobre un riel de 3.3 V con mínimos de 3.0 V (ESP32) y 1.8 V (RFM95). Holgado.

### Tres advertencias de armado

> **1. Polaridad.** Los electrolíticos son polarizados y **al revés explotan**. La red ya está
> correcta: en C2, C5, C32 y C41 el **pin 1 va al riel positivo** (+3V3 o VSW) y el pin 2 a GND,
> que es como está marcado el "+" en la serigrafía del footprint `CP_Radial`. Verificar contra la
> serigrafía antes de soldar, no contra el esquemático (el símbolo se dibuja sin polaridad).
>
> **2. Altura.** Una lata radial mide ~11 mm de alto. A ±14 mm del eje de la placa solo quedan
> 22.7 mm libres dentro del tubo, así que los electrolíticos van en la **banda central** de la
> cara externa, no en los bordes. Si estorban, se acuestan a 90° y se pegan con silicón.
>
> **3. Los pines THT salen por la cara interna, hacia el LiPo del núcleo.** Con el diseño 100 % THT
> quedan **26 puntas de pin** dentro del rectángulo de batería (X 8–50, Y 36–64): 14 del ESP32, 8 del
> LoRa, 2 del SMA y 2 de R12. Se cortan al ras (≤1.5 mm) y se liman, **y va un separador RÍGIDO de
> FR4 o policarbonato de 1 mm en ambas caras internas** — la espuma o el Kapton no detienen una punta
> limada bajo vibración de cohete. **GEN 4.2.2** solo permite Li-Ion con prevención adecuada de fuga
> térmica, así que esto es requisito de norma, no buena práctica.

**Sin tantalio y sin cerámico de potencia en la nave.** Los electrolíticos de aluminio tienen vida
útil por temperatura, irrelevante para un artículo que vuela una vez.

> **Nota sobre R20/R21 (pull-ups I²C):** se dejan **DNP**, fuera del BOM de compra, pero **con sus
> barrenos en la placa**. Los módulos GY-521 traen sus propios pull-ups de 4.7 kΩ, así que
> sumar otros dos bajaba el bus a ~1.4 kΩ sin necesidad. **Comprobación de 10 segundos antes de
> fabricar:** medir con el multímetro la resistencia entre SDA y VCC del módulo GY-521. Si es
> ~4.7 kΩ, quedan DNP. Si sale circuito abierto, se pueblan (es soldar dos resistencias).

## 4. Discretos

| Ref | Componente | Cant | ¿Se tiene? |
|---|---|---|---|
| D2 | LED 3 mm verde (power) | 1 | ✅ |
| D3 | LED 3 mm azul (status) | 1 | ✅ |
| D4 | Diodo 1N4148 (flyback del buzzer) | 1 | ✅ (hay 4) |
| Q1 | Transistor 2N3904 TO-92 (driver del buzzer) | 1 | ✅ (hay 2) |

## 5. Conectores y electromecánica

| Ref | Componente | Cant |
|---|---|---|
| J50 | Header 2×06 2.54 mm **macho** (placa A) | 1 |
| J50 | Header 2×06 2.54 mm **hembra** (placa B) | 1 |
| J1 | Conector JST-PH 2.0 mm 2 pines | 1 |
| J2 | Header 1×02 (pin RBF) | 1 |
| SW1 | Switch deslizable SS12D00 | 1 |
| **Tira hembra 1×20 de 2.54 mm (zócalo del ESP32)** | **2** | ← ver nota abajo |

## 6. Mecánica

| Componente | Cant | Costo aprox. | Notas |
|---|---|---|---|
| PCB 58 × 100 mm, 2 capas, **FR4 1.6 mm** | 2 | 600 | ⚠️ **no pedir 1.0 mm**: la rigidez escala con t³ y aquí es parte del instrumento |
| Separadores M2.5 × 11 mm **metálicos** | **6** | 90 | 4 esquinas + H5 y H6 sobre la línea central |
| Tornillos y tuercas M2.5 | 12 | 60 | |
| Espuma o Kapton de 1 mm | — | 60 | zona de batería, ambas caras internas |
| Cincho de nylon para la batería | 2 | 10 | |


> ### Zócalo del ESP32 — dos advertencias
>
> **1. Altura.** Un zócalo estándar levanta el módulo ~8.5 mm: DevKit (13 mm) + zócalo = **21.5 mm**.
> A ±14 mm del eje de la placa solo quedan 22.7 mm libres dentro del tubo, así que el ESP32
> **tiene que quedar centrado sobre la línea de ancho** y el margen baja a ~1 mm.
> Si se consigue **tira hembra torneada** (de pin maquinado, ~5–6 mm) el problema desaparece y
> además **agarra mejor bajo vibración** — es la opción preferida.
>
> **2. Los acelerómetros NO llevan zócalo.** Un zócalo es una unión elástica: mete su propia
> resonancia entre el sensor y la placa, que es justo lo que el experimento mide. U21 y U25 van
> **soldados directo**, lo más al ras posible. El zócalo es para el ESP32, no para los MPU.
>
> **3. Retención.** Un zócalo puede zafarse por vibración: asegurar el módulo con cincho de nylon
> o un punto de silicón removible en dos esquinas antes de volar.

## 7. Estación terrena (en tierra, no vuela)

El CanSat transmite por LoRa, así que hace falta **un receptor en tierra**. Firmware:
`Firmware/RX_GroundStation/RX_GroundStation.ino` (ya escrito, no requiere cambios).

Sin esta estación **no hay entregable de misión secundaria**: el RSSI y la pérdida de paquetes
contra altitud se miden aquí, no a bordo.

| Componente | Cant | ¿Se tiene? | Costo aprox. (MXN) | Notas |
|---|---|---|---|---|
| ESP32 DevKit (segunda unidad) | 1 | ❌ | 180 | idéntico al de vuelo |
| LoRa RFM95W 433 MHz (segunda unidad) | 1 | ❌ | 250 | **debe ser el mismo chip**: misma frecuencia y syncWord 0x12 |
| Antena 433 MHz con conector SMA | 1 | ❌ | 150 | dipolo básico |
| Cable USB para la laptop | 1 | ✅ | — | la laptop registra el CSV por puerto serie |
| Laptop | 1 | ✅ | — | |
| Power bank USB 5 V | 1 | opcional | 250 | para operar en campo sin laptop enchufada |
| Antena Yagi 433 MHz direccional | 1 | opcional | 600 | mucho más alcance; útil si el CanSat cae lejos |

**Subtotal estación terrena: ~580 MXN** (sin los opcionales).

> **Es la misma estación para cualquiera de los dos experimentos** — no se duplica el gasto.
> Si ya se compró para el experimento de incendios, aquí no se compra nada.

> **Ojo al comprar:** los módulos LoRa vienen en 433 MHz y en 868/915 MHz, y **no se hablan
> entre sí**. Ambos (vuelo y tierra) deben ser **433 MHz**, que es lo que asume el firmware.

## 8. Presupuesto de masa — LASC 1C: **mínimo 200 g, máximo 400 g**

> ⚠️ **Corregido 2026-07-29 contra el manual** (SCSM Ed 7 R02, CAN 6.1.1 Tabla 4 / CAN 6.1.2):
> el form factor 1C es **Ø 66 mm × 105 mm, 200–400 g**, no "máximo 300 g". Y **CAN 6.1.2 obliga a
> llevar lastre** si el CanSat armado no alcanza los 200 g.

| Bloque | g |
|---|---|
| ESP32 DevKit | 9 |
| GPS NEO-6M + antena | 15 |
| LoRa + adaptador + SMA/pigtail | 13 |
| microSD + tarjeta | 4 |
| MPU6050 × 2 | 3 |
| BME280 | 1 |
| TPS63020 | 4 |
| TP4056 + JST + switch + RBF | 6 |
| Buzzer | 2 |
| LiPo 1000 mAh | 20 |
| 2 × PCB FR4 1.6 mm | 36 |
| 6 separadores M2.5 de latón + tornillos | 12 |
| Zócalo del ESP32 (2 tiras hembra) | 4 |
| Conectores, pasivos, cable | 10 |
| Separador rígido de batería | 3 |
| **Electrónica total** | **~142 g** |

Faltan **≥58 g** para llegar al mínimo de 200 g, y sobran 258 g hasta el máximo de 400. Los aportan
estructura, paracaídas y sujeción; si no alcanzan, **lastre**.

⚠️ **La altura de 105 mm es el problema abierto:** las placas miden 100 mm, así que quedan 5 mm
para tapas y sujeción. A resolver con el equipo de estructura.

## 9. Energía

Consumo promedio: ESP32 ~80 mA · GPS 45 mA · microSD ~25 mA · LoRa ~10 mA (TX 120 mA al 5 % de
duty) · MPU × 2 8 mA · BME 1 mA → **~170 mA**. Con **1000 mAh: ~5.9 h** ✅ (ECS 9.1.3 pide ≥4 h).

**Sin el calefactor del MQ-135 el consumo cayó ~47 %** respecto del experimento anterior.

## 10. Total aproximado

| Concepto | MXN |
|---|---|
| **Pendiente de comprar — a bordo (ruta crítica)** | **~1 100** |
| **Pendiente de comprar — estación terrena** | **~580** |
| Ya en existencia (valor de reposición) | ~830 |
| Pasivos THT, discretos, conectores y zócalo | ~250 |
| Fabricación de PCB y mecánica | ~820 |
| **Total del proyecto** | **~3 580** |
| *(opcionales: H3LIS331DL +350 · Yagi +600 · power bank +250)* | *+1 200* |

**A comprar de inmediato: ~1 680 MXN** (1 100 a bordo + 580 en tierra), **menos los radios hasta
confirmar la frecuencia asignada**.

---

## 11. Diferencias contra el BOM de incendios

| Cambio | Efecto |
|---|---|
| ➖ MQ-135 (U22) | −150 mA de consumo, −18 mm del componente más alto |
| ➖ MT3608 boost 5 V (U3) + C4 | **el riel de +5 V desaparece**; todo el sistema a 3.3 V |
| ➖ Divisor R22/R23 y filtro C20 | ya no hay entrada analógica |
| ➖ Tantalios 220 µF (C4, C40) | menos masa y menos riesgo cerca del LiPo |
| ➕ **MPU6050 #2 (U25, 0x69)** | redundancia + medición diferencial. **Cero pines nuevos**: I²C direcciona con AD0 |
| ➕ **C41 100 µF** | bulk de +3V3 en la placa B (pendiente que venía del split) |
| ➖ **C1 (22 µF) y C10 (100 µF)** | bulk redundante en el mismo net que C5 y C2/C32. −2 componentes |
| 🔄 **Todos los pasivos SMD → THT** | ya no hay ni un SMD que conseguir; ver sección 3 |
| 🔄 **R20/R21 → DNP** | los módulos GY-521 ya traen pull-ups de 4.7 kΩ |
| ➕ **2 separadores M2.5** (4 → 6) | sube el primer modo de la placa de ~100–150 Hz a ~400–600 Hz |
| 🔄 LiPo 1000 mAh → **500 mAh ≤5 mm** | −10 g, y cabe en el núcleo del sándwich |
| 🔄 GPS de +5 V a **+3.3 V** | ⚠️ **compuerta:** confirmar fix real a 3.3 V antes de fabricar |
| 🔄 Separadores de nylon → **metálicos** | el nylon amortigua justo lo que se quiere medir |

**El bus J50 no cambió** (sigue 2×06): el pin que llevaba `MQ_AOUT` era GPIO35, input-only, e
iba directo del ESP32 al conector — se renombró a `MPU2_INT` y absorbió el segundo acelerómetro
sin agregar un solo contacto.
