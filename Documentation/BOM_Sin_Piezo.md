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

Referencias retiradas, verificadas contra `placa_sensores/sub_piezo.kicad_sch` — son **exactamente
18** y todas viven en la placa B:

`C50` `C51` `C52` `C53` · `D10`–`D17` · `J3` `J4` · `R50`–`R53`

**La placa A no cambia en absoluto.** `C41` (bulk de 100 µF junto al arnés) **se queda**: no
pertenece al bloque piezo pese a su numeración vecina.

| | Con piezo | Sin piezo |
|---|---|---|
| Componentes que vuelan | 49 | **31** |
| Placa A | 21 | 21 |
| Placa B | 28 | **10** |
| Compras pendientes | ~2 850 MXN | **~2 680 MXN** |
| Presupuesto del proyecto | ~3 900 MXN (USD 205) | **~3 730 MXN (USD 196)** |

El límite de GEN 4.1.1 es USD 1 000, así que el ahorro no es el punto — **el punto es el
calendario**, no el dinero.

## 1. Placa A — Aviónica (21 componentes, sin cambios)

| Ref | Componente | Cant | Encapsulado | ¿Se tiene? |
|---|---|---|---|---|
| U10 | ESP32-WROOM-32E DevKit 40p (USB-C) | 1 | módulo, zócalo torneado | Sí |
| U2 | TPS63020 buck-boost 3.3 V | 1 | módulo | Sí |
| U30 | LoRa RFM95W SX1276 | 1 | módulo + adaptador | **No** |
| U31 | Lector microSD SPI + tarjeta | 1 | módulo | **No** |
| J30 | Conector SMA vertical | 1 | THT | **No** |
| J50 | Campo de 12 barrenos del arnés | 1 | 2×06 P2.54 | Sí |
| BZ1 | Buzzer activo 3 V | 1 | D12, P8.41 | Sí |
| Q1 | Transistor 2N3904 (driver del buzzer) | 1 | TO-92 | Sí |
| D4 | Diodo 1N4148 (flyback del buzzer) | 1 | DO-35 | Sí |
| D2, D3 | LED 3 mm verde y azul | 2 | THT | Sí |
| C2, C5, C32 | 100 µF / 16 V electrolítico | 3 | radial D6.3 P2.5 | **No** |
| C11, C30, C31 | 100 nF disco cerámico | 3 | P5.08 | **No** |
| R10, R12 | 1 kΩ | 2 | axial 1/4 W | Sí |
| R11 | 330 Ω | 1 | axial 1/4 W | Sí |
| R30 | 100 kΩ — pull-up de EN, lógica del RBF | 1 | axial 1/4 W | **No** |

## 2. Placa B — Instrumentos (10 componentes)

| Ref | Componente | Cant | Encapsulado | ¿Se tiene? |
|---|---|---|---|---|
| U21, U25 | MPU6050 GY-521 (0x68 y 0x69) | 2 | módulo | 1 de 2 |
| U20 | BME280 (presión, temperatura, humedad) | 1 | módulo | Sí |
| U24 | GPS NEO-6M GY-GPS6MV2 + antena | 1 | módulo | Sí |
| U40 | TP4056 HW-373 (cargador LiPo 1S) | 1 | módulo | Sí |
| SW1 | Interruptor deslizable SS12D00 (kill switch) | 1 | THT | Sí |
| J1 | Conector JST-PH 2.0 mm (batería) | 1 | THT | Sí |
| J2 | Header 1×02 (pin RBF) | 1 | THT | Sí |
| J50 | Campo de 12 barrenos del arnés | 1 | 2×06 P2.54 | Sí |
| C41 | 100 µF / 16 V electrolítico (bulk junto al arnés) | 1 | radial D6.3 | **No** |
| ~~R20, R21~~ | Pull-ups I²C 4.7 kΩ — **DNP** | 0 | axial, sin poblar | — |

> **R20 y R21 siguen sin poblar**, con sus barrenos puestos. Es independiente del piezo: los módulos
> GY-521 traen sus propios pull-ups de 4.7 kΩ. **Comprobación de 10 segundos antes de fabricar:**
> medir con el multímetro entre SDA y VCC del módulo. Si es ~4.7 kΩ, quedan DNP; si sale abierto,
> se pueblan.

De los 9 componentes poblados de la placa B, **7 son módulos** y solo 3 son THT sueltos. La placa
queda con muy poco que colocar.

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
a `J50` se queda tal cual. Eso importa porque la placa A ya está **colocada y ruteada**, y tocar su
netlist obligaría a repetir ese trabajo.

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
| **BLOQUEADA** | **LoRa RFM95W ×2 (vuelo + tierra) — ver aviso** | 500 |
| **BLOQUEADA** | **Conector SMA + antena — ver aviso** | 150 |
| MEDIA | MPU6050 GY-521 (segunda unidad) | 70 |
| MEDIA | Separadores metálicos M2.5 ×6 + tornillería | 150 |
| MEDIA | Tira hembra torneada ×2 | 120 |
| BAJA | R30 100 kΩ y pasivos sueltos | 30 |
| — | Estación terrena | 580 |
| | **Total pendiente** | **~2 680** |

**Retirado:** *Bloque piezo completo — 2 discos, 8× 1N5819, 2× 220 µF, 4× 1 MΩ, 2× 100 nF,
2 headers, escuadras y topes* — **170 MXN**.

> ## ANTES DE COMPRAR LOS RADIOS
> **ECS 9.2.4 y 9.2.5** exigen que la frecuencia sea legal en Estados Unidos o Brasil y que **la
> asignación se coordine con los organizadores de LASC**. El diseño asume 433 MHz, que es la banda
> ISM de la Región 1 (Europa); en América la banda estándar es 902–928 MHz. Hay que pedir **dos
> asignaciones**, no una: la computadora de vuelo del cohete ocupa el 89 % de su canal. Los módulos
> de 433 y 915 MHz no se hablan y hacen falta cuatro en total.
>
> **Esto no lo desbloquea el retiro del piezo.** Sigue siendo la compra bloqueada más cara y lo
> primero que conviene gestionar.

## 6. Lo que cambia fuera del BOM

### 6.1 Se libera espacio, y es el ahorro que de verdad importa

Desaparecen **las dos zonas libres de 20 × 20 mm en planta × 22 mm de alto**, centradas a ±9.9 mm
de la línea central y obligadas a caer **fuera de las bandas Y = 33 y Y = 67** de `U21`/`U25`. Esa
era la restricción dominante de la colocación de la placa B, que hoy está 🔴 sin colocar con los
16 footprints estacionados fuera del contorno.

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

**Falta correr F8 en la GUI** para bajar el cambio al `.kicad_pcb`, con *"Replace footprints with
those specified in the schematic"* **ENCENDIDO** y *"delete footprints with no symbol"* **APAGADO**.
No hay CLI de esquemático → PCB.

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

> ⚠️ **No usar `git checkout .` ni `git restore .`**: el árbol de trabajo tiene **112 eliminaciones
> pendientes** de los directorios muertos (`Altium/`, `KiCad/IGNIS-1/boards/`,
> `KiCad/IGNIS-1/placa_unificada/`) que un revert amplio resucitaría.
