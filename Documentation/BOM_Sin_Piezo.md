---
subtitle: "Lista de materiales de la variante sin cosecha piezoeléctrica"
author: "Equipo IGNITIA · CanSat IGNIS-1 · Misión de cohete ID 22 · LASC 2026"
date: "30 de julio de 2026"
---

# IGNIS-1 — BOM de la variante sin piezo

> **Estado: APLICADO en el esquemático y el firmware el 2026-07-30, PENDIENTE de aprobación del
> grupo.** Los piezos entraron a petición del grupo, así que la decisión final es de equipo. El
> cambio se hizo sobre la rama `cumplimiento-lasc-y-tht` y **se revierte con un solo comando**
> (§8), por lo que aplicarlo no cierra la puerta.
>
> **Revisado y actualizado el 2026-07-30 por la tarde.** Cambió respecto a la primera versión:
>
> - **§1 — `U30` pasa a RFM95W de 915 MHz con montaje directo, sin adaptador.** Se creó el footprint
>   `IGNIS1:RFM95W_SMD_IGNIS1`. La banda deja de ser la incógnita; lo bloqueado ahora es el canal.
> - **§2 — las instrucciones de R20/R21 estaban equivocadas** y llevaban a la decisión contraria.
>   Medido: 2.2 kΩ al riel interno, no 4.7 kΩ a VCC.
> - **§2 — BME280 verificado genuino** (chip ID `0x60`) y **GPS verificado con fix 3D a 3.3 V**.
> - **§3 — la placa A NO está ruteada**: sus 421 pistas se perdieron en `456c74d`.
> - **§6.1 — la placa B tiene 18 footprints**, no 16. **§7 — el F8 ya se corrió** en ambos PCB.
> - **§8 — el aviso de git ya no aplica**: el árbol está limpio.

Referencias retiradas, verificadas contra `placa_sensores/sub_piezo.kicad_sch` — son **exactamente
18** y todas viven en la placa B:

`C50` `C51` `C52` `C53` · `D10`–`D17` · `J3` `J4` · `R50`–`R53`

**El retiro del piezo no toca la placa A.** `C41` (bulk de 100 µF junto al arnés) **se queda**:
no pertenece al bloque piezo pese a su numeración vecina. La placa A sí cambió ese mismo día por
otros motivos —montaje directo del LoRa y eliminación de C2, C5 y C11— pasando de 21 a 18
componentes.

| | Con piezo | Sin piezo |
|---|---|---|
| Componentes que vuelan | 49 | **28** |
| Placa A | 21 | **18** |
| Placa B | 28 | **10** |
| Compras pendientes | ~2 850 MXN | **~2 580 MXN** |
| Presupuesto del proyecto | ~3 900 MXN (USD 205) | **~3 630 MXN (USD 191)** |

El límite de GEN 4.1.1 es USD 1 000, así que el ahorro no es el punto — **el punto es el
calendario**, no el dinero.

## 1. Placa A — Aviónica (18 componentes)

| Ref | Componente | Cant | Encapsulado | ¿Se tiene? |
|---|---|---|---|---|
| U10 | ESP32-WROOM-32E DevKit 40p (USB-C) | 1 | módulo, zócalo torneado | Sí |
| U2 | TPS63020 buck-boost 3.3 V | 1 | módulo | Sí |
| U30 | LoRa RFM95W SX1276 **915 MHz** | 1 | **módulo pelón, montaje directo** | **No** |
| U31 | Lector microSD SPI + tarjeta | 1 | módulo | **No** |
| J30 | Conector SMA vertical | 1 | THT | **No** |
| J50 | Campo de 12 barrenos del arnés | 1 | 2×06 P2.54 | Sí |
| BZ1 | Buzzer activo 3 V | 1 | D12, P8.41 | Sí |
| Q1 | Transistor 2N3904 (driver del buzzer) | 1 | TO-92 | Sí |
| D4 | Diodo 1N4148 (flyback del buzzer) | 1 | DO-35 | Sí |
| D2, D3 | LED 3 mm verde y azul | 2 | THT | Sí |
| C32 | 100 µF / 16 V electrolítico | 1 | radial D6.3 P2.5 | **No** |
| C30, C31 | 100 nF disco cerámico | 2 | P5.08 | **No** |
| R10, R12 | 1 kΩ | 2 | axial 1/4 W | Sí |
| R11 | 330 Ω | 1 | axial 1/4 W | Sí |
| R30 | 100 kΩ — pull-up de EN, lógica del RBF | 1 | axial 1/4 W | **No** |

> ### C2, C5 y C11 ELIMINADOS — los módulos ya traen su capacitancia (2026-07-30)
>
> Inspeccionando el módulo físico se ve que **no solo trae los cerámicos MLCC** junto a la bobina de
> 2.2 µH, sino también **tres tantalios de 100 µF** (código `107`): uno en `VIN` y **dos** en `VOUT`.
> O sea el módulo lleva **100 µF a la entrada y 200 µF a la salida**, en el mismo nodo donde el
> diseño ponía C5 y C2.
>
> | Cap del proyecto | Riel | Junto a | ¿Redundante? |
> |---|---|---|---|
> | ~~C5~~ 100 µF | `VSW` | entrada de U2 | **Sí** — el módulo ya trae 100 µF ahí |
> | ~~C2~~ 100 µF | `+3V3` | salida de U2 | **Sí** — el módulo ya trae 200 µF ahí |
> | ~~C11~~ 100 nF | `+3V3` | ESP32 `U10` | **Sí** — el DevKit trae sus cerámicos junto al WROOM |
> | **C32** 100 µF | `+3V3` | LoRa / microSD, extremo lejano | **No**, a ~40 mm del regulador |
> | **C41** 100 µF | `+3V3` | J50, placa B | **No**, al otro lado del arnés |
>
> **La diferencia es la distancia.** C32 y C41 existen porque entre ellos y el regulador hay decenas
> de milímetros de pista, un conector y 12 conductores de arnés — eso es inductancia, y un capacitor
> del otro lado no la compensa. C2 y C5 no tienen esa excusa.
>
> En `456c74d` ya se habían borrado C1 y C10 por redundantes, pero se conservaron C2 y C5 asumiendo
> que el módulo solo traía cerámicos. La inspección física mostró que además trae 300 µF de tantalio.
>
> **Se eliminaron del esquemático y del PCB**, no quedaron ni como DNP: el barreno de rescate no
> valía el espacio ni el keep-out de ruteo en la zona más disputada de la placa.
>
> Motivo inmediato del cambio: **son latas de 11 mm y no cabían.** La banda central de la cara
> externa es justo el espacio que se le disputa al DevKit. Se liberan dos posiciones y **4 puntas THT
> dejan de apuntar al LiPo**, lo que ayuda con GEN 4.2.2.
>
> **C11 se eliminó por el mismo criterio.** El DevKit ESP32 lleva sus propios cerámicos pegados al
> módulo WROOM, más cerca del chip de lo que C11 podría estar nunca. Y además —comprobado en la
> foto del DevKit— trae un **tantalio de 100 µF** (código `J107`, 6.3 V) en el lado de 3.3 V, que
> **sí cuelga del riel `+3V3`** porque la alimentación se inyecta directamente en los pines `3V3`
> (1, 16 y 17), o sea la salida de su regulador.
>
> **Inventario de bulk resultante en `+3V3`: ~500 µF repartidos** — 200 µF en el módulo TPS63020,
> ~100 µF en el DevKit, C32 en el extremo de LoRa/microSD y C41 en la placa B. Sobra.
>
> ⚠️ Ojo con los nombres: el módulo TPS63020 tiene su propia serigrafía `C4`/`C5`/`C8`, que **no**
> son los `C2`/`C5` del esquemático.

> ### U30 — banda 915 MHz y montaje directo, sin adaptador (2026-07-30)
>
> **Banda.** El módulo a comprar es el **RFM95W de 915 MHz** (SX1276 en 902–928 MHz, la ISM de
> Región 2). Es la banda correcta para América y coincide con la que usa la computadora de vuelo del
> cohete. Para el firmware es **una línea**: `LORA_FREQ` es un `#define`. ~$200 MXN c/u, hacen falta
> **2** (vuelo + tierra) = $400, dentro de los 500 presupuestados.
>
> ⚠️ **Que la banda sea correcta NO resuelve la colisión con el cohete.** Su computadora de vuelo
> ocupa el **89 % de su canal** (98 bytes cada 600 ms a SF9/BW125). Hay que pedirle al equipo del
> cohete su **frecuencia central exacta** y separarse al menos **2 MHz**. Además, en Brasil ANATEL
> **no libera toda la banda**: el tramo **907.5–915 MHz está asignado a servicios móviles**; lo libre
> es **902–907.5** y **915–928 MHz**. Conviene elegir en **918–925 MHz** y dejar los 915 exactos como
> margen. Sigue haciendo falta la coordinación de ECS 9.2.4/9.2.5, pero ahora la petición a LASC es
> concreta.
>
> **Montaje directo, se elimina el adaptador.** El módulo pelón trae 16 contactos castellados a
> **paso de 2.0 mm**; las tiras de pines y los barrenos del PCB son de **2.54 mm**, así que *no* se
> le pueden poner pines: al octavo hay 4.3 mm de desfase. La solución previa era una tarjeta
> adaptadora que traduce el paso. Se cambió a **montaje directo sobre la placa A** porque:
>
> 1. **Las medidas dejan de ser una suposición.** El footprint del adaptador llevaba escrito
>    `ROW SPACING + PIN ORDER NOMINAL VERIFICAR` — la tarjeta verde es genérica y no publica
>    dimensiones. El módulo pelón sí tiene datasheet.
> 2. **Es un experimento de vibración.** Se elimina una junta soldada y ~10 mm de altura; el módulo
>    queda pegado al PCB, más rígido y con menos masa en voladizo.
> 3. Una pieza menos que comprar y esperar.
>
> Costo: hay que **soldar contactos castellados** —medios barrenos en el canto, de lo más fácil
> dentro del SMD— y con eso el proyecto **deja de ser 100 % THT**. Aun así conviene comprar **un
> adaptador de respaldo**: permite montar el módulo en protoboard para probar el enlace antes de
> tener las placas.
>
> #### ⚠️ Footprint: no usar el de KiCad tal cual
>
> KiCad trae `RF_Module:HOPERF_RFM9XW_SMD`, con la geometría correcta, **pero numera según el
> datasheet** (columna derecha 16 arriba → 9 abajo). El símbolo del proyecto `IGNIS1:LoRa_RFM65W`
> usa una convención **posicional** (9 arriba → 16 abajo). Asignar el de KiCad directamente pondría
> **+3V3 en el pad DIO4**, **GND en el pad DIO1**, la antena en DIO2 y dejaría el módulo **sin
> alimentación**: lo destruiría.
>
> Por eso se creó **`IGNIS1:RFM95W_SMD_IGNIS1`** — misma geometría del datasheet (paso 2.0 mm, filas
> a 15.06 mm), con la columna derecha renumerada a la convención del proyecto. Verificado pin a pin
> contra el pinout físico: **los 16 coinciden**. El netlist no cambió salvo el nombre del footprint,
> y el ERC quedó igual (0 errores, 49 warnings).
>
> **El símbolo y el footprint del adaptador siempre fueron consistentes entre sí**, así que el diseño
> anterior no estaba mal; simplemente no seguía la numeración del datasheet. `LoRa_RFM95_adapter` se
> conserva por si se vuelve al adaptador.

## 2. Placa B — Instrumentos (10 componentes)

| Ref | Componente | Cant | Encapsulado | ¿Se tiene? |
|---|---|---|---|---|
| U21, U25 | MPU6050 GY-521 (0x68 y 0x69) | 2 | módulo | 1 de 2 |
| U20 | BME280 (presión, temperatura, humedad) | 1 | módulo | Sí, **verificado genuino** |
| U24 | GPS NEO-6M GY-GPS6MV2 + antena | 1 | módulo | Sí, **verificado a 3.3 V** |
| U40 | TP4056 HW-373 (cargador LiPo 1S) | 1 | módulo | Sí |
| SW1 | Interruptor deslizable SS12D00 (kill switch) | 1 | THT | Sí |
| J1 | Conector JST-PH 2.0 mm (batería) | 1 | THT | Sí |
| J2 | Header 1×02 (pin RBF) | 1 | THT | Sí |
| J50 | Campo de 12 barrenos del arnés | 1 | 2×06 P2.54 | Sí |
| C41 | 100 µF / 16 V electrolítico (bulk junto al arnés) | 1 | radial D6.3 | **No** |
| ~~R20, R21~~ | Pull-ups I²C — **DNP, confirmado por medición** | 0 | axial, sin poblar | — |

> ### R20 y R21 se quedan sin poblar — medido el 2026-07-30, ya no es suposición
>
> ⚠️ **Corrección.** Una versión previa de este documento decía que los GY-521 traen 4.7 kΩ y mandaba
> comprobarlo midiendo **SDA→VCC**, poblando las resistencias si salía abierto. **Las tres cosas
> estaban mal y esa instrucción llevaba a la decisión contraria.**
>
> | Medición (módulo suelto, **sin alimentar**) | Valor |
> |---|---|
> | GY-521 SDA → VCC | **~2 MΩ, "abierto"** ← el falso negativo |
> | **GY-521 SDA → SCL** | **4.5 kΩ** → **2.2 kΩ** por línea |
> | **BME280 SDA → SCL** | **19.6 kΩ** → **10 kΩ** por línea |
>
> Los pull-ups del GY-521 **van al riel interno de 3.3 V**, después del regulador del módulo, y el
> LDO bloquea hacia atrás: por eso desde VCC se ven como circuito abierto. **La medición válida es
> `SDA → SCL`**, que recorre los dos pull-ups en serie —se divide entre 2— y funciona sin importar a
> qué riel vayan.
>
> **Balance del bus:** `2.2k || 2.2k || 9.8k = 989 Ω` → **3.34 mA** de sumidero (límite I²C 3 mA, un
> 11 % encima) y **168 ns** de subida (límite 300 ns). Aceptable: los 3 mA son la condición bajo la
> cual se garantiza `V_OL ≤ 0.4 V`, y a 3.34 mA el MPU6050 baja la línea a ~0.1 V reales contra un
> umbral de entrada de 0.99 V — casi 10× de margen.
>
> **Poblar R20/R21 dejaría el bus en ~700 Ω y 4.7 mA, eso sí fuera de especificación.** Los barrenos
> se quedan como salida de emergencia. Detalle completo en `Rediseno_v2_Dinamica.md` §3.3.

De los 9 componentes poblados de la placa B, **7 son módulos** y solo 3 son THT sueltos. La placa
queda con muy poco que colocar.

> ### Dos módulos verificados sobre hardware el 2026-07-30
>
> **U20 es un BME280 genuino, no un BMP280.** El módulo comprado es el de 4 pines con serigrafía
> `BME/BMP280` y `GY-BMEP` —la misma placa para las dos variantes, así que la etiqueta no
> distingue—, y ese formato es el que más se vende mal identificado. Leído el registro `0xD0`:
> **`0x60` en la dirección `0x76`** (`0x58` habría sido BMP280). Importaba porque el BMP280 no mide
> humedad, obligatoria por **SAT 1.1.2**, y porque `Adafruit_BME280::begin()` valida el ID y habría
> tumbado también presión, temperatura y el altímetro. Sketch: `Firmware/Test_BME280/`.
>
> **U24 adquiere y mantiene fix 3D alimentado a 3.3 V.** Era la duda abierta desde que se eliminó el
> MT3608 y desapareció el riel de +5 V. Medido con antena de parche al cielo: **4–5 satélites usados
> de 14 vistos, SNR 49 dB-Hz, HDOP 5.0, posición válida 190 s sin cortes, 1 error de checksum en
> 83 498 caracteres.** **El riel de +5 V no hace falta.** Sketch: `Firmware/Test_GPS/`.

## 3. Mecánica y armado

Único renglón retirado: *"Escuadras en L, tuercas de masa punta y topes"* (2 juegos, ~60 MXN),
que estaba contabilizado dentro de la partida del bloque piezo.

| Componente | Cant | Costo aprox. | Notas |
|---|---|---|---|
| PCB 58 × 100 mm, 2 capas, FR4 **1.6 mm** | 2 | 600 | **No pedir 1.0 mm**: la rigidez escala con t³ y aquí es parte del instrumento |
| Separadores M2.5 × 11 mm **metálicos** | 6 | 90 | Latón o aluminio. **No nylon**: fluye bajo vibración y amortigua justo lo que se mide |
| Tornillos y tuercas M2.5 | 12 | 60 | Los de H5 y H6 con **cabeza baja ≤2 mm**: quedan debajo del DevKit |
| Tira hembra torneada 1×20 (zócalo del ESP32) | 2 | 120 | **Obligatoria, no preferida**: la de pin estampado levanta 8.5 mm y no cabe en el tubo |
| Lámina rígida de FR4 o policarbonato 1 mm | 1 | 80 | Seguridad de la batería, exigido por GEN 4.2.2 |
| **Soldadura sin plomo** (Sn99/Ag0.3/Cu0.7) | 1 | 250 | **STR 8.2.4 prohíbe el plomo** |
| Alambre trenzado 26–28 AWG para el arnés | — | 20 | 12 conductores × ~40 mm |
| Cincho de nylon y termofusible | — | 30 | Alivio de esfuerzo y sujeción de la batería |
| LiPo 1S **1000 mAh**, ≤6 mm de espesor | 1 | — | **Ya se tiene.** Da 5.9 h; la de 500 mAh daba 2.9 y no cumple ECS 9.1.3 |

**El arnés sigue siendo de 12 conductores y el conector no cambia ni un pin.**

⚠️ **Corrección.** Una versión previa de este documento afirmaba que las señales de piezo no
cruzaban `J50`. **Es falso**, y el netlist lo desmiente: `PZ1_V` iba por `J50.5` y `PZ2_V` por
`J50.2` hasta `GPIO35`/`GPIO36` del ESP32, que vive en la placa A. Sí cruzaban.

Al retirar el bloque, esos dos nets **sobreviven como líneas de un solo nodo** — quedan como
**reserva** hacia dos entradas ADC1 *input-only*, que son entradas analógicas limpias. Pinout final:

| Pin | Net | | Pin | Net |
|---|---|---|---|---|
| 1 | VSW | | 7 | EN_RBF |
| 2 | **libre** (era PZ2_V) | | 8 | SDA |
| 3 | GND | | 9 | SCL |
| 4 | GND | | 10 | MPU_INT |
| 5 | **libre** (era PZ1_V) | | 11 | GPS_TX |
| 6 | +3V3 | | 12 | GPS_RX |

**Consecuencia importante: la placa A no requiere ningún cambio.** Su cableado de `GPIO35`/`GPIO36`
a `J50` se queda tal cual, y con él la colocación y el pinout del conector.

> ⚠️ **Corrección 2026-07-30.** Aquí se afirmaba que la placa A ya estaba *"colocada y ruteada"*.
> **No lo está.** Contando `(segment` en el historial de git aparece que las **dos** placas
> estuvieron ruteadas y dejaron de estarlo: `d6cb49a` tenía **421 pistas en la placa A y 30 en la
> B**, y `456c74d` —la conversión a THT, que regeneró los `.kicad_pcb` por script— las dejó en
> **0 y 0**, además de llevarse 5 footprints de la placa B. La pérdida quedó disfrazada de trabajo
> pendiente porque ese commit lista "planos de tierra y ruteo" entre lo por hacer.
>
> El argumento de no tocar la placa A **sigue siendo válido**, solo que por su colocación y su
> pinout, no por un ruteo que hoy no existe. El cobre es recuperable de `d6cb49a` como referencia,
> pero no revertible tal cual: desde entonces los footprints pasaron de SMD a THT, se borraron C1 y
> C10 y se agregaron R30, C41 y U25. Ver `HANDOFF.md` §7.0.

## 4. Estación terrena (no vuela, no cuenta para el presupuesto de LASC)

Sin cambios.

| Componente | Cant | ¿Se tiene? | Costo aprox. |
|---|---|---|---|
| ESP32 DevKit (segunda unidad) | 1 | No | 180 |
| LoRa RFM95W (misma banda que el de vuelo) | 1 | No | 250 |
| Antena con conector SMA | 1 | No | 150 |
| Laptop y cable USB | 1 | Sí | — |
| Antena Yagi direccional (opcional) | 1 | No | 600 |

## 5. Compras pendientes

| Prioridad | Concepto | MXN |
|---|---|---|
| ALTA | Módulo microSD + tarjeta clase 10 | 150 |
| ALTA | Fabricación de los 2 PCB | 600 |
| ALTA | Lámina rígida 1 mm + soldadura sin plomo | 330 |
| **BLOQUEADA** | **LoRa RFM95W 915 MHz ×2 (vuelo + tierra) — falta el canal, ver aviso** | 400 |
| **BLOQUEADA** | **Conector SMA + antena — ver aviso** | 150 |
| MEDIA | MPU6050 GY-521 (segunda unidad) | 70 |
| MEDIA | Separadores metálicos M2.5 ×6 + tornillería | 150 |
| MEDIA | Tira hembra torneada ×2 | 120 |
| BAJA | R30 100 kΩ y pasivos sueltos | 30 |
| — | Estación terrena | 580 |
| | **Total pendiente** | **~2 580** |

**Retirado:** *Bloque piezo completo — 2 discos, 8× 1N5819, 2× 220 µF, 4× 1 MΩ, 2× 100 nF,
2 headers, escuadras y topes* — **170 MXN**.

> ## ANTES DE COMPRAR LOS RADIOS
> **ECS 9.2.4 y 9.2.5** exigen que la frecuencia sea legal en Estados Unidos o Brasil y que **la
> asignación se coordine con los organizadores de LASC**.
>
> ✅ **La banda ya no es la incógnita (2026-07-30).** El diseño asumía 433 MHz —ISM de Región 1,
> Europa— y eso era el error. La banda correcta para América es **902–928 MHz**, y se confirmó que la
> computadora de vuelo del cohete opera ahí. Se compra el **RFM95W de 915 MHz**; para el firmware es
> una línea (`LORA_FREQ`).
>
> ⛔ **Lo que sigue bloqueado es el canal, no la banda.** Falta:
> 1. **Preguntar al equipo del cohete su frecuencia central exacta** — "900 y algo" no basta. Ocupan
>    el **89 % de su canal**, así que caer encima garantiza colisiones y perder la misión secundaria
>    obligatoria.
> 2. **Pedir la asignación a LASC**, ya con una petición concreta: *"el cohete de la misión ID 22
>    opera en [X] MHz; solicitamos para IGNIS-1 una frecuencia en 915–928 MHz separada al menos
>    2 MHz"*. Con 26 MHz de banda sobra espacio.
> 3. Considerar que en Brasil **ANATEL no libera 907.5–915 MHz** (servicios móviles). Lo libre es
>    **902–907.5** y **915–928**; conviene elegir en **918–925 MHz**.
>
> Se necesitan **2 módulos** (vuelo + tierra), no cuatro: eso último aplicaba solo mientras se dudaba
> entre 433 y 915.
>
> **Sigue siendo lo primero que conviene gestionar**, porque depende de terceros y tiene días de
> espera.

## 6. Lo que cambia fuera del BOM

### 6.1 Se libera espacio, y es el ahorro que de verdad importa

Desaparecen **las dos zonas libres de 20 × 20 mm en planta × 22 mm de alto**, centradas a ±9.9 mm
de la línea central y obligadas a caer **fuera de las bandas Y = 33 y Y = 67** de `U21`/`U25`. Esa
era la restricción dominante de la colocación de la placa B, que hoy sigue 🔴 **sin colocar**: sus
**18 footprints** están estacionados fuera del contorno. (Eran 16 hasta que el F8 del 2026-07-30
metió `C41` y `U25`, que faltaban en el PCB.)

Sin piezo, la placa B pasa a ser una colocación ordinaria de 7 módulos y 3 componentes THT.

### 6.2 Ruta crítica mecánica: desaparece completa

Discos aún sin comprar (más tiempo de envío), escuadras en L, prensado de la raíz entre tabletas de
FR4 sin taladrar el disco, epóxica con **24 h de curado**, y la sintonía **iterativa** por masa
punta — armar, golpear, medir f₀ con el propio MPU, cambiar tuerca, repetir. Eso es lo que no cabe
antes del cierre del 11 de agosto.

### 6.3 Firmware

`GPIO35` y `GPIO36` (ADC1_CH7 y ADC1_CH0) quedan libres, sumándose a 21, 22, 34 y 39. Se retiraron
`PZ_C_MED`, `PZ_TAU_EF`, `PZ_DIV`, `MS_PIEZO`, los `#define` de pin, el muestreo a 20 Hz, la
atenuación del ADC, el renglón `# piezo:` de la cabecera del CSV y el diagnóstico serial de `E_alm`.

**El CSV pasa de 17 a 15 columnas** — se van `pz1_V` y `pz2_V`:

```
t_ms,estado,alt_m,vv_ms,P_hPa,T_C,HR_pct,gmax_g,vib_g,lat,lon,sats,gps_alt_m,perdidas,saturadas
```

Cualquier script en tierra que asuma 17 columnas hay que ajustarlo.

### 6.4 Análisis — corrección a una afirmación previa

⚠️ **El hueco de `analisis_vuelo.py` NO desaparece por completo.** El script ignora el CSV por
completo (`sys.argv[2]` nunca se lee), pero el CSV no es solo del piezo: **`HR_pct`, presión y GPS
viven ahí también**, y de ellos dependen el entregable 4 (tasa de caída del paracaídas) y el 8
(objetivo mínimo de misión, SAT 1.1.2).

| Punto de §7.2 del HANDOFF | Sin piezo |
|---|---|
| 1. Parser del CSV con cabecera `#` | **Sigue haciendo falta** (baro, GPS, humedad) |
| 2. `E_alm` y la integral de `E_in` con suavizado antes de derivar | Se elimina |
| 3. Energía acumulada por fase / alineación de relojes | Se simplifica: la alineación de relojes sigue, el término de energía no |
| 4. Modelo de cosecha del entregable 6 | Se elimina |
| 5. Lámina `piezo.png` y renglones de `resumen.txt` | Se elimina |
| 6. Correr sin CSV sin reventar | Deja de ser relevante: el CSV pasa a ser obligatorio |

Lo que se va es **la parte difícil** —el suavizado Savitzky-Golay antes de derivar, la integral de
fuga, el modelo de cosecha—, no el trabajo completo. Queda un parser de CSV y sus gráficas.

### 6.5 Masa: no es un problema

Se retiran 18 componentes y dos voladizos, pero el mínimo de LASC es **200 g** y la electrónica va
en ~129 g: **ya había que agregar lastre**. La masa liberada se absorbe sin costo, y el lastre es
más fácil de colocar donde convenga al balance que un voladizo con posición obligada.

### 6.6 Cumplimiento LASC

Ningún incumplimiento abierto se resuelve ni se agrava. Los 18 componentes menos en la placa B
**reducen puntas de soldadura sobre el LiPo**, pero **GEN 4.2.2 sigue exigiendo la barrera rígida
de 1 mm** — sigue comprándose, y por eso la lámina se queda en prioridad ALTA.

### 6.7 Entregables

Sobreviven **6 de 9**: perfil de aceleración por fases, espectro de vibración del quemado, choque de
eyección y apertura, desempeño del paracaídas, temperatura/humedad/presión, y calidad del enlace
contra altitud.

Se pierden los tres de energía: `E_alm` en dos resonancias, validación del modelo de cosecha, y la
regla de diseño reutilizable.

**La respuesta a la objeción de duplicación del grupo no se toca**: la transmisibilidad y el posible
aliaseo de la computadora de vuelo del cohete son argumentos de acelerómetro, no de piezo.

## 7. Qué se cambió en KiCad, y cómo se verificó

Se retiró el nodo `(sheet ...)` de `sub_piezo` de la raíz de `placa_sensores.kicad_sch` (líneas
1022–1060, 39 líneas). **No se usó regex de bloques** — la trampa del HANDOFF §9 — sino un escáner
de paréntesis que ignora los que van dentro de strings, con estos guardas antes de escribir:

- Los límites se localizan desde la propiedad `Sheetfile`, retrocediendo al `(sheet` de **un solo
  tab**, no por texto.
- El bloque aislado debe tener balance **0** y contener exactamente **un** `(sheet`.
- El balance del archivo completo debe ser idéntico antes y después.

**Diff de netlist — el resultado exacto:**

| Verificación | Resultado |
|---|---|
| Referencias desaparecidas | `C50 C51 C52 C53 D10–D17 J3 J4 R50 R51 R52 R53` — **las 18, ni una más** |
| Referencias aparecidas | **ninguna** |
| Componentes restantes | 12 |
| `GND` | 22 → 12 nodos |
| Pinout de `J50` | **sin cambios**, pines 2 y 5 quedan libres |
| ERC placa B | **0 errores**, 42 warnings (era 58) |
| ERC placa A | 49 violaciones, **idéntica a su línea base** — no se tocó |

Los warnings de la placa B bajaron por los 18 `endpoint_off_grid` de los wires del piezo. Aparecen
**2 `isolated_pin_label` nuevos**: son precisamente `PZ1_V` y `PZ2_V` convertidos en líneas de
reserva de un solo nodo. Son esperados y benignos.

> **`sub_piezo.kicad_sch` se conservó en disco**, ya fuera de la jerarquía. No lo carga KiCad ni
> aparece en el netlist, y hace que revertir sea volver a injertar un nodo en vez de recrear la
> hoja. Si el grupo confirma el retiro, conviene borrarlo para no sumar otro archivo muerto a los
> que el HANDOFF §6 ya advierte.

✅ **F8 corrido en los dos PCB el 2026-07-30**, con *"Replace footprints with those specified in the
schematic"* **ENCENDIDO** y *"delete footprints with no symbol"* **APAGADO**. Entraron los footprints
que faltaban: **`R30`** en la placa A y **`C41`** y **`U25`** en la placa B. No hay CLI de
esquemático → PCB, por eso era un paso manual.

## 8. Cómo revertir

**El cambio de diseño vive en dos archivos.** Revertir solo eso devuelve el piezo al esquemático y
al firmware, dejando la documentación describiendo el retiro:

```bash
git checkout 84ab43b -- \
  KiCad/IGNIS-1/placa_sensores/placa_sensores.kicad_sch \
  Firmware/Vuelo_Dinamica/Vuelo_Dinamica.ino
```

**Revert completo**, incluyendo la documentación:

```bash
git checkout 84ab43b -- \
  KiCad/IGNIS-1/placa_sensores/placa_sensores.kicad_sch \
  KiCad/IGNIS-1/docs/Rediseno_v2_Dinamica.md \
  Firmware/Vuelo_Dinamica/Vuelo_Dinamica.ino \
  Documentation/HANDOFF.md \
  Documentation/Propuesta_Experimento_v2.md \
  Documentation/Experimento_v2_Dinamica_y_Piezo.md
rm Documentation/Experimento_v3_Dinamica.md Documentation/BOM_Sin_Piezo.md
```

`sub_piezo.kicad_sch` no se tocó, así que no hace falta restaurarlo: sigue en disco, íntegro.

> ⚠️ **Usar rutas explícitas, nunca `git checkout .` ni `git restore .`.** Aunque hoy el árbol está
> limpio —el aviso previo sobre 112 eliminaciones pendientes ya no aplica—, el repo **sigue
> versionando 75 archivos de directorios muertos** (`Altium/`, `KiCad/IGNIS-1/boards/`,
> `KiCad/IGNIS-1/placa_unificada/`). Un revert amplio en un momento en que haya cambios sin
> commitear los mezclaría con lo vivo. Ver el mapa de qué está vivo y qué está muerto en
> `HANDOFF.md` §6.
