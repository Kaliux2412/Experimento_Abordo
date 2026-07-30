---
subtitle: "Definición del experimento, mapa de pines y lista completa de materiales"
author: "Equipo IGNITIA · CanSat IGNIS-1 · Misión de cohete ID 22 · LASC 2026"
date: "30 de julio de 2026"
---

# IGNIS-1 v3 — Ambiente vibratorio del vuelo

> **Este documento reemplaza a `Experimento_v2_Dinamica_y_Piezo.md`**, que queda superado y no debe
> citarse. El único cambio de fondo es el **retiro del bloque de cosecha piezoeléctrica**; todo lo
> demás se conserva. El porqué del retiro y la verificación del cambio están en `BOM_Sin_Piezo.md`.

## 0. Por qué se retiró el piezo

El bloque piezoeléctrico se agregó al v2 a petición del grupo. Se retiró el **2026-07-30** por
**calendario, no por física**: la ruta crítica no era el circuito —trivial, todo THT— sino la
mecánica. Discos aún sin comprar, escuadras en L, prensado de la raíz entre tabletas de FR4 sin
taladrar el disco, epóxica con **24 h de curado**, y una sintonía **iterativa** por masa punta
(armar, golpear, medir f₀, cambiar tuerca, repetir). Eso no cabía antes del cierre del 11 de agosto,
y bloqueaba la colocación de la placa B, que a su vez bloquea la fabricación de los PCB.

Lo que se ganó: desaparecen las dos zonas libres de **20 × 20 mm en planta × 22 mm de alto** con
posición obligada, que eran la restricción dominante de la placa B.

Lo que se perdió, con honestidad: los tres entregables de energía y el encadenamiento entre espectro
y energía cosechada. **El experimento de dinámica se sostiene solo** — de hecho fue la propuesta
original, elegida por requerir cero hardware nuevo.

## 1. Qué mide el experimento

**¿Qué ambiente mecánico recibe realmente una carga útil dentro de un cohete?** Vibración del motor
y su espectro, perfil de aceleración, choque de eyección, apertura de paracaídas, oscilación y giro
en descenso.

El instrumento son **dos acelerómetros a 500 Hz** montados sobre apoyos rígidos. La variable de
interés no es solo la magnitud sino el **espectro**: antes de poner cualquier sensor científico en
un cohete hay que conocer el ambiente que lo va a sacudir.

> **Historia que explica el diseño.** El experimento original era detección de condiciones de
> incendio con un **MQ-135**, y no funcionó: el heater necesita 24–48 h de burn-in, consume
> ~150 mA, responde en decenas de segundos contra un vuelo de ~3 min, y en descenso la lectura la
> domina el viento. **Todo criterio de diseño desde entonces prioriza no repetir ese modo de falla:
> nada que dependa de un umbral de arranque, y ningún resultado que sea "no hubo dato".** Los
> acelerómetros siempre entregan dato.

### 1.1 La objeción de duplicación, y la respuesta

**Objeción:** el cohete ya tiene su propia computadora de vuelo (SRAD) → parece duplicación.

**Respuesta:** no duplica física, duplica *narrativa*. Duplicar un **instrumento** es normal;
duplicar un **entregable** es lo que mata una propuesta.

1. La FC del cohete mide el **fuselaje**. IGNIS-1 mide **dentro de la carga útil, a través de su
   montaje**. La razón entre ambas señales es la **transmisibilidad**, un dato que hoy el equipo de
   cohete *estima* en vez de medir.
2. Si la FC muestrea a ~100 Hz con DLPF ancho, sus datos arriba de 50 Hz están **aliaseados**.
   ⚠️ **Esto no se puede afirmar hasta tener los parámetros de la FC** — hay que pedirle al equipo
   del cohete su Fs, rango ±g y configuración del DLPF.

**Ninguno de los dos argumentos dependía del piezo.** El retiro no los toca.

## 2. Mapa de pines y bus

### 2.1 ESP32

| Señal | GPIO | Señal | GPIO |
|---|---|---|---|
| SDA | 33 | SCK | 18 |
| SCL | 32 | MISO | 19 |
| NSS LoRa | 5 | MOSI | 23 |
| LoRa RST | 14 | CS microSD | 13 |
| DIO0 | 26 | MPU1_INT | 27 |
| Buzzer | 25 | LED status | 4 |
| GPS_TX → RX2 | 16 | — | — |

**Libres:** GPIO21, 22, 34, 39, y ahora también **35 y 36**.

GPIO35 y GPIO36 (ADC1_CH7 y ADC1_CH0) son *input-only* y sin pull-up interno: entradas analógicas
limpias. **Siguen cableados a `J50.5` y `J50.2`** — el cableado de la placa A no se tocó, porque ya
está colocada y ruteada. Quedan como dos líneas de reserva con entrada ADC en el otro extremo.

### 2.2 Arnés de 12 conductores

El conector macho/hembra board-to-board **se reemplaza por un arnés cableado**, por tres razones:
no se consiguió el conector; obliga a que una placa sea espejo de la otra; y su altura acoplada
(8.5 + 2.54 = 11.04 mm) tiene que coincidir con los separadores de 11 mm, o sea **0.04 mm de
margen** — bajo vibración eso es contacto intermitente por fretting, que falla en vuelo y no en
banco.

**No hace falta cambiar el diseño:** el footprint 2×06 ya es un campo de 12 barrenos THT y se le
suelda alambre directo. Si aparece el conector, se puebla sin rediseñar.

```
 1  VSW        2  libre (era PZ2_V)
 3  GND        4  GND
 5  libre      6  +3V3
    (era PZ1_V)
 7  EN_RBF     8  SDA
 9  SCL       10  MPU1_INT
11  GPS_TX    12  GPS_RX
```

**El pinout no se movió ni un pin.** Los pines 2 y 5 quedan sin señal; se pueden dejar sin crimpar
o conservar como reserva hacia las dos entradas ADC. Se había quitado antes `MPU2_INT` (era solo
diagnóstico de salud; el muestreo lo gobierna el temporizador) y los pines repetidos de VSW, porque
el arnés lleva un conductor por net.

> **Reglas de armado del arnés — no opcionales.** El modo de falla clásico de un arnés en cohete es
> la fatiga del alambre en la junta de soldadura.
>
> 1. Alambre trenzado 26–28 AWG, punta estañada, **soldado**. Nada de jumpers tipo Dupont: los
>    crimpados sueltos son el primer sospechoso en cualquier falla por vibración.
> 2. **Alivio de esfuerzo obligatorio** en las dos salidas: silicón o termofusible, lazo de
>    servicio y cincho a un separador.
> 3. Llevar el arnés **pegado al borde de la cola, fuera del rectángulo de batería**
>    (X 8–50, Y 36–64 mm). Alambre suelto rozando un LiPo con puntas de pin al lado es peor que el
>    conector rígido.
> 4. Consecuencia aceptada: el sándwich queda **una sola pieza**. Si se necesita separabilidad, se
>    pone header en una placa y alambre soldado en la otra.

## 3. Entregables

1. Perfil de aceleración del vuelo completo, anotado por fase.
2. Espectro de vibración del encendido, con frecuencias dominantes: la firma estructural del cohete.
3. Choque de eyección y de apertura de paracaídas, en magnitud y duración.
4. Desempeño del paracaídas: tasa de caída, frecuencia pendular, giro acumulado.
5. Temperatura, humedad y presión del aire — objetivo mínimo de misión (LASC SAT 1.1.2).
6. Calidad del enlace de radio contra altitud — misión secundaria obligatoria.

**Entregable derivado, y el más valioso para el equipo:** la **transmisibilidad** entre el fuselaje
(FC del cohete) y el interior de la carga útil, que hoy nadie mide.

# 4. Lista completa de materiales

Extraída de los esquemáticos con `kicad-cli sch export bom`, no escrita a mano.
**El diseño no tiene ni un componente SMD.** Total que vuela: **31 componentes**.

## 4.1 Placa A — Aviónica (21 componentes)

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

## 4.2 Placa B — Instrumentos (10 componentes)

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

> **R20 y R21 quedan sin poblar** pero con sus barrenos: los módulos GY-521 traen sus propios
> pull-ups de 4.7 kΩ. **Comprobación de 10 segundos antes de fabricar:** medir con el multímetro la
> resistencia entre SDA y VCC del módulo. Si es ~4.7 kΩ, quedan DNP; si sale abierto, se pueblan.

## 4.3 Mecánica y armado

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

## 4.4 Estación terrena (no vuela, no cuenta para el presupuesto de LASC)

| Componente | Cant | ¿Se tiene? | Costo aprox. |
|---|---|---|---|
| ESP32 DevKit (segunda unidad) | 1 | No | 180 |
| LoRa RFM95W (misma banda que el de vuelo) | 1 | No | 250 |
| Antena con conector SMA | 1 | No | 150 |
| Laptop y cable USB | 1 | Sí | — |
| Antena Yagi direccional (opcional) | 1 | No | 600 |

## 4.5 Compras pendientes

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

**Presupuesto total del proyecto: ~3 730 MXN ≈ USD 196**, contra el límite de **USD 1 000** que
fija GEN 4.1.1. La estación terrena no cuenta para ese límite.

> ## ANTES DE COMPRAR LOS RADIOS
> **ECS 9.2.4 y 9.2.5** exigen que la frecuencia sea legal en Estados Unidos o Brasil y que **la
> asignación se coordine con los organizadores de LASC**. El diseño asume 433 MHz, que es la banda
> ISM de la Región 1 (Europa); en América la banda estándar es 902–928 MHz.
>
> Hay que pedir **dos asignaciones**, no una: la computadora de vuelo del cohete transmite 98 bytes
> cada 600 ms a SF9/BW125 = **89 % de ocupación del canal**. Si el CanSat va en la misma frecuencia
> las colisiones son seguras. Los módulos de 433 y 915 MHz **no se hablan** y hacen falta cuatro en
> total. Del lado del software `LORA_FREQ` es un `#define`: una línea.

## 5. Estado del firmware

Compilaba en **30 % de flash y 8 % de RAM** antes de la poda del piezo; el retiro solo quita código,
así que la cifra puede bajar pero no subir. ⚠️ **La compilación no se ha vuelto a verificar tras el
retiro** — `arduino-cli` no estaba instalado en la máquina donde se hizo el cambio. Verificar con:

```bash
arduino-cli compile --fqbn esp32:esp32:esp32 Firmware/Vuelo_Dinamica/
```

Lo que se retiró: `PZ_C_MED`, `PZ_TAU_EF`, `PZ_DIV`, `MS_PIEZO`, los `#define` de pin, el muestreo a
20 Hz, la atenuación del ADC, el renglón `# piezo:` de la cabecera del CSV y el diagnóstico serial
de `E_alm`.

**El CSV pasa de 17 a 15 columnas:**

```
t_ms,estado,alt_m,vv_ms,P_hPa,T_C,HR_pct,gmax_g,vib_g,lat,lon,sats,gps_alt_m,perdidas,saturadas
```

Se conserva de la versión anterior la corrección de un defecto que **corrompía el registro
completo**: el buffer entre tareas aceptaba escrituras parciales y podía partir un registro de 32 B,
corriendo todo el binario a partir de ahí.

> **Pendiente crítico de análisis.** `Firmware/Vuelo_Dinamica/analisis_vuelo.py` **ignora el CSV por
> completo**: el docstring anuncia `analisis_vuelo.py vuelo000.bin [vuelo000.csv]` pero `sys.argv[2]`
> no se lee nunca. **Esto sigue siendo un problema sin el piezo**, porque `HR_pct`, presión y GPS
> viven solo en el CSV, y de ellos dependen los entregables 4 y 5. Falta el parser del CSV
> —incluyendo las líneas `#` de cabecera— y la alineación de los tiempos de fase del `.bin` con la
> marca de tiempo del CSV, que corren en **relojes distintos**.

## 6. Plan de pruebas — todo sin cohete

| Prueba | Cómo | Qué valida |
|---|---|---|
| Estrés de memoria 30 min | 500 Hz continuo en mesa, contar huecos | Buffer y throughput |
| **Shake test** | Motor con masa excéntrica a RPM conocidas | Que la FFT recupere la frecuencia inyectada. Es la prueba que demuestra que el instrumento está calibrado |
| Drop test | Caída a un colchón desde 2–3 m | Detección de choque, transición de estados, integridad del archivo |
| Péndulo | Colgar de una cuerda de 1 m | Frecuencia medida contra teórica |
| **Prueba de golpe** | Golpe seco a la placa montada + FFT del propio MPU | Primer modo de la placa > 400 Hz. **Compuerta antes de fabricar**: si la placa resuena en la banda de interés, se mide el PCB en vez del cohete |
| Caminata GPS + LoRa | 200–500 m con la estación fija | RSSI, pérdida de paquetes, secuencia |
| Ensayo completo | Ciclo entero y correr el análisis | Cadena de punta a punta |

## 7. Trabajo pendiente de hardware

| # | Tarea | Dónde |
|---|---|---|
| 1 | **F8 en la placa B** para bajar el retiro del piezo al `.kicad_pcb` | GUI |
| 2 | F8 en la placa A con *"Replace footprints"* encendido; voltear C30 y C31 al frente | GUI |
| 3 | **Mover `U10` a x local ≥ 23.35** (recomendado 24.70): con el perfil de alturas corregido no cabe donde está | GUI, placa A |
| 4 | Colocar la placa B — los 16 footprints siguen estacionados fuera del contorno (x 175–350) | GUI |
| 5 | `R20`/`R21` siguen como **SMD 0805** en el PCB pese al cambio a THT del esquemático | GUI, placa B |
| 6 | Planos de tierra y ruteo de ambas placas | GUI |
| 7 | **Compuerta:** GPS con fix real alimentado a 3.3 V | Protoboard |
| 8 | **Compuerta:** primer modo de la placa > 400 Hz | Placa desnuda montada |
| 9 | Medir pull-ups del GY-521 y corriente del buzzer | Multímetro |

**F8 debe correrse con *"Replace footprints with those specified in the schematic"* ENCENDIDO y
*"delete footprints with no symbol"* APAGADO.**

Verificación al día de hoy: **ERC 0 errores en ambas placas** (placa A 49 warnings, placa B 42),
diff de netlist comprobado referencia por referencia en el retiro del piezo, y firmware con
verificación estática pero **sin compilar**.

⚠️ **La colocación de la placa A ya NO está validada geométricamente.** El perfil de alturas se
corrigió el 2026-07-30 y `U10` no cabe donde está — ver `Rediseno_v2_Dinamica.md` §2.0.

---

## Documentos de referencia

- `BOM_Sin_Piezo.md` — registro del retiro del piezo y su verificación
- `Propuesta_Experimento_v2.md` — propuesta breve para los asesores
- `Cumplimiento_LASC_SCSM.md` — auditoría de las 96 cláusulas del reglamento
- `../KiCad/IGNIS-1/docs/Rediseno_v2_Dinamica.md` — diseño mecánico y de placas
- `../Firmware/Vuelo_Dinamica/` — firmware de vuelo y análisis
- ⛔ `Experimento_v2_Dinamica_y_Piezo.md` — **superado por este documento**
