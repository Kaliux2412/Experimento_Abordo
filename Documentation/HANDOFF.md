---
subtitle: "Documento de traspaso — estado completo del proyecto y cómo continuarlo"
author: "Equipo IGNITIA · CanSat IGNIS-1 · Misión de cohete ID 22 · LASC 2026"
date: "30 de julio de 2026"
---

# IGNIS-1 — Traspaso y estado del proyecto

## 0. Cómo usar este documento

Está escrito para que **un asistente de IA sin contexto previo** (otra sesión de Claude, ChatGPT,
etc.) o una persona nueva en el equipo pueda retomar el trabajo sin re-derivar nada.

**Vigente al 30 de julio de 2026.** Si la fecha de hoy es muy posterior, verificar contra `git log`
antes de confiar en el apartado de estado.

**Orden de lectura recomendado:**

1. Este documento, completo. Da el mapa y las trampas.
2. `Documentation/Experimento_v3_Dinamica.md` — **el documento maestro del experimento**.
   Qué se mide, mapa de pines, BOM completo, plan de pruebas.
3. `Documentation/BOM_Sin_Piezo.md` — por qué se retiró el piezo y cómo se verificó el cambio.
4. `KiCad/IGNIS-1/docs/Rediseno_v2_Dinamica.md` — diseño mecánico y reparto de placas.
5. `Documentation/Cumplimiento_LASC_SCSM.md` — auditoría de las 96 cláusulas del reglamento.
6. Solo si se toca firmware: `Firmware/Vuelo_Dinamica/README.md` y el `.ino`.

**Regla que evita el 80 % de los errores en este repo:** hay muchos directorios obsoletos.
Ver §6 antes de abrir cualquier archivo de KiCad.

---

## 1. El proyecto en una página

**IGNIS-1** es un CanSat que vuela en la **Latin American Space Challenge (LASC), 2–5 de septiembre
de 2026**, en Iacanga, Brasil, dentro del cohete de la misión ID 22 del mismo equipo.

Se rige por el **Satellite Challenge Standards Manual, Edición 7 Revisión 2** (efectivo 27 jun 2026;
copia local en `~/Downloads/`). Form factor **1C: Ø 66 mm × 105 mm, 200–400 g**.

**El experimento a bordo mide el ambiente vibratorio** que recibe la carga útil: espectro de
vibración del quemado, choque de eyección y de apertura de paracaídas, oscilación y giro en
descenso. El instrumento son **dos acelerómetros a 500 Hz** sobre apoyos rígidos.

El entregable con más valor es la **transmisibilidad**: la razón entre lo que mide la computadora de
vuelo del cohete en el fuselaje y lo que mide IGNIS-1 dentro de la carga útil. Hoy ese número se
estima; con las dos mediciones se mide.

> ### ⚠️ El bloque piezoeléctrico se RETIRÓ el 2026-07-30
> El experimento tenía una segunda mitad —cosecha piezoeléctrica, dos voladizos sintonizados a ~80
> y ~200 Hz— que **ya no existe en el esquemático ni en el firmware**. Se retiró por **calendario,
> no por física**: la mecánica del voladizo (armado, epóxica con 24 h de curado, sintonía iterativa
> por masa punta, discos aún sin comprar) no cabía antes del cierre del 11 de agosto, y sus dos
> zonas libres de 20 × 20 × 22 mm con posición obligada bloqueaban la colocación de la placa B.
>
> **Es una decisión pendiente de aprobación del grupo** —los piezos entraron a petición suya— y se
> revierte con un comando. Todo el detalle, la verificación y el revert: `BOM_Sin_Piezo.md`.

> **Historia que explica el diseño.** El experimento original era detección de condiciones de
> incendio con un **MQ-135**, y **no funcionó**: el heater necesita 24–48 h de burn-in, consume
> ~150 mA, responde en decenas de segundos contra un vuelo de ~3 min, y en descenso la lectura la
> domina el viento. El equipo pidió ideas nuevas el 28 de julio con **dos semanas** de ventana. Se
> eligió dinámica de vuelo por ser **cero hardware nuevo**. Los piezos se agregaron después, a
> petición del grupo. **Todo criterio de diseño desde entonces prioriza no repetir el modo de falla
> del MQ-135: nada que dependa de un umbral de arranque, y ningún resultado que sea "no hubo dato".**

---

## 2. Estado actual — tabla de semáforo

| Área | Estado | Detalle |
|---|---|---|
| Definición del experimento | 🟡 Cerrada, con cambio reciente | Confirmada 2026-07-29; **piezo retirado 2026-07-30, falta ratificarlo con el grupo** |
| Bloque piezo | ✅ **Retirado** | Fuera del esquemático y del firmware, con diff de netlist verificado. Ver `BOM_Sin_Piezo.md` |
| Firmware de vuelo | 🟢 **Compila** | Verificado 2026-07-30 tras la poda: **29 % flash / 8 % RAM** (era 30 / 8) |
| Script de análisis | 🔴 **Incompleto** | **Ignora el CSV por completo.** Sigue siendo problema sin el piezo: presión, humedad y GPS viven solo ahí. Ver §7.2 |
| Esquemáticos (ambas placas) | 🟢 ERC 0 errores | Placa A 49 warnings, placa B 42. **1 stub `+3V3` al aire en la placa A** — ver §10 |
| PCB placa A (poder + cerebro) | 🔴 Colocada, **SIN RUTEAR** | ⚠️ **Las 421 pistas que tenía se destruyeron en el commit `456c74d`.** Ver §7.0. Además la validación de alturas era contra un perfil equivocado, §7.1 |
| PCB placa B (sensores) | 🔴 **Sin colocar y sin rutear** | 18 footprints (F8 corrido 2026-07-30), aún fuera del contorno. Sus 30 pistas también se perdieron en `456c74d` |
| Cumplimiento LASC | 🟡 8 incumplimientos | 1 corregido, 7 abiertos. Ver §5 |
| Compra de radios | ⛔ **BLOQUEADA** | ✅ Banda resuelta: **RFM95W 915 MHz**, montaje directo. ⛔ Falta el **canal**: pedir su frecuencia al equipo del cohete y la asignación a LASC. Ver §5 y `BOM_Sin_Piezo.md` §1 |
| Rama git | — | `cumplimiento-lasc-y-tht`, 6 commits sobre `main`, **sin mergear** |

---

## 3. Arquitectura del hardware

### 3.1 Envolvente mecánica

Dos placas de **58 × 100 mm** en sándwich, **separación 11 mm**, sostenidas por **6 espárragos
metálicos M2.5** (no nylon: fluye bajo vibración y amortigua justo lo que se mide).

- Componentes **solo en las caras externas**. Las internas llevan cobre y soldaduras.
- **La batería LiPo 1S 1000 mAh va dentro del sándwich**, entre H5 y H6, zona X 8–50 / Y 36–64.
  Eso pone la masa dominante sobre el eje del tubo, que es lo que quiere un experimento de dinámica.
- Barrenos: H1–H4 en las esquinas, **H5 (29, 33) y H6 (29, 67)** al centro de ancho, que son los
  apoyos rígidos de los dos acelerómetros.
- Origen local en la esquina inferior izquierda; **+Y apunta a la nariz**.

**⚠️ El perfil de altura libre se corrigió el 2026-07-30 y las dos tablas anteriores eran erróneas.**
La correcta está en `Rediseno_v2_Dinamica.md` §2.0:

```
h(x) = √(31.5² − x²) − 7.1        x = mm desde la línea central de ancho
```

El 7.1 es `separación/2 + espesor del FR4` = 5.5 + 1.6. **Ese 1.6 es el que faltaba.**

| x (mm) | 0 | 5 | 10 | 15 | 20 | 25 | 29 |
|---|---|---|---|---|---|---|---|
| **Altura libre (mm)** | 24.4 | 24.0 | 22.8 | 20.6 | 17.2 | 12.1 | 5.2 |

### 3.2 Reparto de placas

| | Placa A — `placa_poder_cerebro/` | Placa B — `placa_sensores/` |
|---|---|---|
| Contenido | ESP32 DevKit, TPS63020, LoRa RFM95, microSD, SMA, buzzer, LEDs, RBF | 2 × MPU6050, BME280, GPS NEO-6M, TP4056, switch |
| Componentes | 21 | **10** (eran 28 con el piezo) |
| Criterio del reparto | **EMI**: el conmutador y la radio lejos de los sensores analógicos | |

Unidas por **J50**, un par macho-hembra 2×06 de 2.54 mm, 9 nets. El conector **no cambia** con el
rediseño v2.

### 3.3 Mapa de pines del ESP32

| Señal | GPIO | Señal | GPIO |
|---|---|---|---|
| SDA | 33 | SCK | 18 |
| SCL | 32 | MISO | 19 |
| NSS LoRa | 5 | MOSI | 23 |
| LoRa RST | 14 | CS microSD | 13 |
| DIO0 | 26 | MPU1_INT | 27 |
| Buzzer | 25 | LED status | 4 |
| GPS_TX → RX2 | 16 | Libres | 21, 22, 34, 39, **35, 36** |

GPIO35 y 36 son *input-only* y sin pull-up interno: entradas analógicas limpias. Quedaron libres al
retirarse el piezo, pero **siguen cableados a `J50.5` y `J50.2`** — la placa A no se tocó para no
alterar su colocación ni el pinout del conector. Son dos líneas de reserva con entrada ADC en el otro
extremo. (El motivo original citaba que la placa A "ya está ruteada"; **no lo está** — ver §7.0.)

### 3.4 El conector J50

Pinout final, sin cambios respecto al diseño con piezo salvo que los pines 2 y 5 quedaron libres:

```
 1  VSW        2  libre (era PZ2_V)
 3  GND        4  GND
 5  libre      6  +3V3    (5 era PZ1_V)
 7  EN_RBF     8  SDA
 9  SCL       10  MPU1_INT
11  GPS_TX    12  GPS_RX
```

---

## 4. Sección retirada — definiciones de energía del piezo

Esta sección definía las tres energías del experimento de cosecha (`E_mec`, `E_gen`, `E_alm`) y por
qué solo se medía la última. **Ya no aplica: el bloque piezo se retiró el 2026-07-30.**

Se conserva el número de sección para no romper las referencias cruzadas de §5 en adelante. La
física sigue siendo correcta y está en `Experimento_v2_Dinamica_y_Piezo.md` §1.1 por si el grupo
revierte la decisión.

> **La lección que sí sobrevive**, y que aplica a cualquier cantidad que se reporte: nombrar con
> precisión lo que se midió, no lo que se quiso medir. Aquel error —llamar "energía cosechada" a lo
> que era energía almacenada en un capacitor— lo detecta un juez en diez segundos.

---

## 5. Cumplimiento LASC — lo que falla

Auditoría completa de las 96 cláusulas en `Documentation/Cumplimiento_LASC_SCSM.md`. Resumen no
técnico para reuniones en `Resumen_Cumplimiento_para_Grupo.md`.

**Números reales que contradicen suposiciones viejas del equipo:** masa **200–400 g** (el mínimo
obliga a **agregar** lastre, la electrónica va en ~129 g), altura **105 mm**, autonomía **mínimo
4 h**.

| # | Cláusula | Incumplimiento | Estado |
|---|---|---|---|
| 1 | SAT 1.1.2 | El firmware configuraba humedad pero nunca la leía | ✅ **Corregido** |
| 2 | ECS 9.1.6/9.1.7 | **El RBF está invertido**: hoy hay que *insertar* el pin para que haya energía; la norma pide lo contrario | 🔴 Fix propuesto, no aplicado |
| 3 | GEN 4.3.2 | Batería no accesible para reemplazo (va en el núcleo del sándwich) | 🔴 Riesgo de LRR |
| 4 | STR 8.2.4 | **Prohíbe el plomo** → soldadura 60/40 queda fuera | 🔴 Comprar sin plomo |
| 5 | ECS 9.2.4/9.2.5 | **Frecuencia sin coordinar.** Todo el diseño asume 433 MHz (ISM Región 1); en América es 902–928 | ⛔ **Bloquea la compra** |
| 6 | GEN 4.2.2 | 26 puntas de pin THT sobre el LiPo; espuma o Kapton no bastan | 🔴 Falta barrera rígida de 1 mm |
| 7 | CAN 6.1.3/6.1.4 | Antenas solo arriba o abajo, nunca en los lados. El SMA es radial | 🔴 Llevar el cable a una tapa |
| 8 | GEN 4.1.4 | Sobrevivir 20 g, pero el MPU6050 satura en ±16 g | 🟡 Argumento para el H3LIS331DL |
| — | **Altura 105 mm** | Placas de 100 mm dejan **5 mm** para tapas y estructura | 🔴 **Problema mecánico mayor sin resolver** |

> ### ⛔ Antes de comprar los radios
> Hay que pedir **dos asignaciones de frecuencia**, no una: la computadora de vuelo del cohete
> transmite 98 bytes cada 600 ms a SF9/BW125 = **89 % de ocupación del canal**. Si el CanSat va en la
> misma frecuencia, las colisiones son seguras. Los módulos de 433 y 915 MHz **no se hablan** y hacen
> falta cuatro en total. Del lado del software `LORA_FREQ` es un `#define`: una línea.

**Sí cumple:** presupuesto (≈USD 205 contra el límite de 1000) · sin desprendimientos · sistema de
localización (buzzer + GPS) · protección de batería (TP4056 + PCM) · comunicación inalámbrica ·
materiales del canister.

---

## 6. Mapa de archivos — qué es fuente de verdad y qué está muerto

**Este repo tiene mucho directorio obsoleto. Abrir el equivocado es el error más caro que se puede
cometer aquí.**

### ✅ Vivo — el diseño actual

```
KiCad/IGNIS-1/placa_poder_cerebro/     ← PLACA A. Colocada, SIN rutear (ver 7.0)
    placa_poder_cerebro.kicad_sch      raíz jerárquica
    sub_cerebro.kicad_sch  sub_energia.kicad_sch  sub_rf.kicad_sch
KiCad/IGNIS-1/placa_sensores/          ← PLACA B. Sin colocar
    placa_sensores.kicad_sch
    sub_sensores.kicad_sch  sub_carga.kicad_sch
KiCad/IGNIS-1/footprints/IGNIS1.pretty/   footprints custom
KiCad/IGNIS-1/docs/Rediseno_v2_Dinamica.md
Firmware/Vuelo_Dinamica/               ← firmware de vuelo
Firmware/RX_GroundStation/             ← estación terrena, no requiere cambios
Documentation/                          ← toda la documentación vigente
```

### ⛔ Muerto — no editar, no citar, no confiar

| Ruta | Qué fue |
|---|---|
| `KiCad/IGNIS-1/boards/` y `boards_backup_2/` | Diseño viejo de **5 placas** (carga, cerebro, energia, rf, sensores) |
| `KiCad/IGNIS-1/placa_unificada/` | Intento de placa única que **no cupo** en 100 × 60 |
| `KiCad/IGNIS-1/sheets/` y `IGNIS-1.kicad_sch` (raíz) | Jerarquía original, anterior al split |
| `KiCad/Project/` | Proyecto original, anterior a IGNIS-1 |
| Cualquier `.history/` | Autoguardado del editor |
| `Documentation/BOM_Experimento_Incendios.md` | Experimento MQ-135 cancelado |
| `Documentation/Experimento_Dinamica_Vuelo.md` | v1 del experimento, **anterior al piezo**. Superado por el v3, que es su mismo alcance mejor documentado |
| `Documentation/Experimento_v2_Dinamica_y_Piezo.md` | **v2, con piezo. Superado el 2026-07-30 por el v3.** Se conserva solo por si el grupo revierte el retiro: su §2.3 tiene el diseño completo del voladizo |
| `KiCad/IGNIS-1/placa_sensores/sub_piezo.kicad_sch` | Hoja del bloque piezo, **ya fuera de la jerarquía**. No la carga KiCad ni aparece en el netlist |
| `Documentation/Propuesta_Experimento_Dinamica.md` | v1 de la propuesta, superada por `Propuesta_Experimento_v2.md` |
| `KiCad/IGNIS-1/docs/Split_2_Placas.md` | v1 del split. **Su tabla de alturas está marcada como errónea** |

### Documentos vigentes, por propósito

| Archivo | Para qué |
|---|---|
| `Experimento_v3_Dinamica.md` | **Documento maestro.** Experimento, pines, BOM, pruebas |
| `BOM_Sin_Piezo.md` | Registro del retiro del piezo, su verificación y cómo revertirlo |
| `Propuesta_Experimento_v2.md` | Propuesta breve y no técnica, para asesores y jueces |
| `Cumplimiento_LASC_SCSM.md` | Auditoría de las 96 cláusulas |
| `Resumen_Cumplimiento_para_Grupo.md` | Versión condensada de lo anterior, para reuniones |
| `Rediseno_v2_Dinamica.md` | Mecánica, reparto de placas, perfil de alturas |
| `build_pdf.sh` | Genera los PDF. Uso: `./build_pdf.sh Archivo.md` |

---

## 7. Trabajo pendiente, en orden

### 7.0 🔴 Ninguna de las dos placas está ruteada — el cobre se perdió

Descubierto el 2026-07-30 contando `(segment` en el historial de git. **Las dos placas estuvieron
ruteadas y dejaron de estarlo.**

| Commit | Placa A | Placa B |
|---|---|---|
| `d6cb49a` "Rutear placa_poder_cerebro y reposicionar footprints de placa_sensores" | **421 pistas** · 26 footprints | **30 pistas** · 21 footprints |
| `456c74d` "Placas: todo a THT…" | **0** | **0** · 16 footprints |
| Hoy | 0 | 0 |

`456c74d` regeneró los `.kicad_pcb` por script para la conversión a THT y con eso borró las 451
pistas y 5 footprints de la placa B. Su mensaje lista "planos de tierra y ruteo" como pendiente, así
que la pérdida quedó disfrazada de trabajo por hacer. **Documentos posteriores —incluida la versión
anterior de este archivo— siguieron afirmando "placa A colocada y ruteada". Era falso.**

**El cobre es recuperable de git** (`git show d6cb49a:KiCad/IGNIS-1/placa_poder_cerebro/placa_poder_cerebro.kicad_pcb`),
pero **no se puede revertir tal cual**: desde entonces los footprints pasaron de SMD a THT, se
borraron C1 y C10, y se agregaron R30, C41 y U25. Sirve de referencia para rehacer el ruteo, no de
restauración.

**Lección para el proyecto:** al regenerar un `.kicad_pcb` por script, contar `(segment` antes y
después. El ERC no lo ve, el DRC tampoco avisa, y `kicad-cli` reporta `unrouted=0` cuando falta la
tabla de nets (§10).

### 7.1 🔴 Mover el DevKit 0.65 mm — placa A

Con el perfil de alturas corregido, `U10` **no cabe donde está**. Está centrado en **x local 22.70**,
no en la línea central (29); con sus 25.4 mm de ancho su borde crítico queda a **19.0 mm** del eje de
ancho, donde hay **18.02 mm** libres y el DevKit con zócalo torneado necesita **18.5**.

- Offset máximo admisible: **18.35 mm** → mover `U10` a **x local ≥ 23.35**.
- Recomendado **x local 24.70** (2 mm) para margen, si `U30`/`U31` (ambos en x local 47.5) lo
  permiten sin traslape.
- Centrarlo en 29 daría 21.7 mm de holgura pero lo empuja contra `U30`/`U31`.
- **Consecuencia:** la afirmación "colocación de la placa A validada geométricamente" de documentos
  previos **ya no vale**. Repetir la validación con la tabla de §3.1. El resto de componentes sí pasa.

### 7.2 🔴 El análisis no lee el CSV

`Firmware/Vuelo_Dinamica/analisis_vuelo.py` **ignora el CSV por completo**: el docstring anuncia
`analisis_vuelo.py vuelo000.bin [vuelo000.csv]` pero `sys.argv[2]` no se lee nunca.

> ⚠️ **Esto NO se resolvió al quitar el piezo, y es fácil creer que sí.** El `.bin` a 500 Hz solo
> trae acelerómetros. `HR_pct`, presión y GPS viven **solo en el CSV**, y de ellos dependen el
> entregable 4 (tasa de caída y desempeño del paracaídas) y el 5 (objetivo mínimo de misión,
> SAT 1.1.2). Sin parser de CSV faltan dos entregables.

Falta:

1. Parser del CSV **incluyendo las líneas `#` de cabecera**, donde van banderas de sensores y
   offsets de calibración.
2. Alinear los tiempos de fase del `.bin` (BOOST / COAST / DESCENSO) con la marca de tiempo del
   CSV — **corren en relojes distintos**.
3. Perfil barométrico de descenso, frecuencia pendular y giro acumulado a partir de las columnas
   del CSV, más la traza GPS.
4. Que siga corriendo **sin CSV** sin reventar, saltándose esa sección.

Lo que se fue con el piezo era la parte difícil —suavizado Savitzky-Golay antes de derivar, la
integral de fuga, el modelo de cosecha—. Lo que queda es un parser y sus gráficas, y **se puede
escribir y validar ya** contra un CSV sintético, sin esperar al shake test.

### 7.3 🔴 Colocar y rutear la placa B

Los 16 footprints están estacionados fuera del contorno (x 175–350); solo los 6 barrenos están
dentro. Además:

- **Falta F8 para bajar el retiro del piezo al `.kicad_pcb`.** El esquemático ya no tiene los 18
  componentes, pero el PCB sí. No hay CLI de esquemático → PCB: es manual, en la GUI.
- F8 debe correrse con **"Replace footprints with those specified in the schematic" ENCENDIDO** y
  **"delete footprints with no symbol" APAGADO**.
- `R20`/`R21` siguen como **SMD 0805** en el PCB pese al cambio a THT del esquemático.
- En placa A falta F8 también, y **voltear C30 y C31 al frente**.

✅ **Ya no aplica la restricción que dominaba esta colocación**: las dos zonas libres de 20 × 20 mm
en planta × 22 mm de alto, con centro obligado a ±9.9 mm de la línea central y fuera de las bandas
de U21/U25. La placa B es ahora una colocación ordinaria de 7 módulos y 3 componentes THT.

### 7.4 🟡 Compuertas antes de fabricar

| Compuerta | Cómo | Por qué |
|---|---|---|
| ~~GPS con fix real a 3.3 V~~ | ✅ **CERRADA 2026-07-30** | Fix **3D** sostenido 190 s, 4–5 satélites usados de 14 vistos, SNR 49 dB-Hz, 1 error de checksum en 83 498 caracteres. Sketch: `Firmware/Test_GPS/` |
| Primer modo de la placa **> 400 Hz** | Golpe seco a la placa montada + FFT del propio MPU | Si la placa resuena en la banda de interés, se mide el PCB en vez del cohete |
| ~~Pull-ups del GY-521~~ | ✅ **CERRADA 2026-07-30** | Medido: 2.2 kΩ por línea, al riel interno de 3.3 V. `R20`/`R21` se quedan DNP. Ver §7.6 |
| ~~Pull-ups del BME280~~ | ✅ **CERRADA 2026-07-30** | Medido: 10 kΩ por línea. Bus total 989 Ω / 3.34 mA — aceptable. Ver §7.6 |
| ~~¿BME280 o BMP280?~~ | ✅ **CERRADA 2026-07-30** | Chip ID `0x60` en 0x76 → **BME280 genuino**. SAT 1.1.2 cubierto. Sketch: `Firmware/Test_BME280/` |
| ~~Compilar el firmware~~ | ✅ **CERRADA 2026-07-30** | Compila: 29 % flash / 8 % RAM |

### 7.6 🟡 Pull-ups del I²C — medidos, con una compuerta abierta

**El bus corre a 400 kHz y no es negociable:** leer los dos MPU (14 registros cada uno) a 500 Hz
consume ~720 µs del presupuesto de 2000 µs por tick; a 100 kHz serían ~2.7 ms y no cabe.

**Medición del GY-521 (2026-07-30), módulo suelto y sin alimentar:**

| Medición | Valor | Lectura |
|---|---|---|
| SDA → VCC | ~2 MΩ | abierto |
| **SDA → SCL** | **4.5 kΩ** | dos pull-ups en serie → **2.2 kΩ cada uno** |

No se contradicen: **los pull-ups van al riel interno de 3.3 V**, después del regulador del módulo, y
el LDO bloquea hacia atrás. Por eso **medir SDA→VCC no sirve como compuerta** y da un falso negativo;
la buena es **SDA→SCL**.

**Medición del BME280, mismo método:** SDA→SCL = **19.6 kΩ** → **10 kΩ** por línea.

**Balance final del bus:** `2.2k || 2.2k || 9.8k = 989 Ω` → **3.34 mA** de sumidero (límite 3 mA,
**11 % encima**) y **168 ns** de subida (límite 300 ns, holgado).

**No tocar nada.** El exceso del 11 % es aceptable: los 3 mA son la condición bajo la cual se
garantiza `V_OL ≤ 0.4 V`, y a 3.34 mA el MPU6050 baja la línea a ~0.1 V reales contra un umbral de
0.99 V — casi 10× de margen. **`R20`/`R21` se quedan DNP**: poblarlas daría ~700 Ω y 4.7 mA, eso sí
fuera de especificación.

> ### ✅ ¿BME280 o BMP280? — VERIFICADO 2026-07-30, es genuino
> El módulo adquirido es el de **4 pines** (VIN, GND, SCL, SDA) con serigrafía `BME/BMP280` y
> `GY-BMEP` — o sea la placa que el fabricante usa para **las dos** variantes, así que la serigrafía
> no distingue. Y ese formato es el que más se vende etiquetado como BME280 siendo un **BMP280, que
> no mide humedad**.
>
> Importaba porque la humedad es obligatoria por **SAT 1.1.2**, y además `Adafruit_BME280::begin()`
> valida el ID del chip: con un BMP280 devuelve `false` y se pierden también **presión, temperatura y
> el altímetro**, y con él la máquina de estados del vuelo.
>
> **Resultado medido: chip ID `0x60` en la dirección `0x76` → BME280 genuino.** (`0x58` habría sido
> BMP280.) Responde en la primera dirección que prueba el firmware. **Compuerta cerrada.**
>
> Sketch reutilizable: **`Firmware/Test_BME280/`**. Barre el bus y decodifica el registro `0xD0` sin
> usar la librería Adafruit, a propósito: un `begin()` que falla no distingue entre dirección mala,
> cableado malo y chip equivocado. Sirve también como **verificación del bus completo antes de
> soldar**: con los dos MPU conectados debe listar `0x68`, `0x69` y `0x76`.

### 7.7 ✅ GPS a 3.3 V — verificado el 2026-07-30

Al eliminarse el MT3608 desapareció el riel de **+5 V** y el GPS quedó colgado de **+3V3**. El
GY-GPS6MV2 trae un LDO pensado para entrada de 5 V, así que a 3.3 V le queda margen de caída casi
nulo y el NEO-6M consume ráfagas de ~67 mA mientras adquiere. El bring-up anterior solo había visto
tramas NMEA **sin antena y sin fix**, lo cual no prueba nada: un módulo sin señal también emite
tramas, vacías.

**Medido en protoboard, alimentado a 3.3 V, antena de parche con vista de cielo:**

| | Tras la ventana (vidrio) | **Antena al cielo** |
|---|---|---|
| Satélites a la vista | 3–4 | **6 → 14** |
| Satélites usados | 0–3 | **4–5 → fix 3D** |
| SNR máximo | 41 dB-Hz | **49 dB-Hz** |
| HDOP | 6.6 | **5.0** |
| Posición válida | no | **sostenida 190 s sin cortes** |
| Errores de checksum | 0 / 21 500 | **1 / 83 498** (la trama truncada del arranque) |

**Veredicto: el GPS adquiere y mantiene fix 3D a 3.3 V. El riel de +5 V no hace falta.** La posición
reportada coincide con la ubicación real de la prueba.

Dos matices para no citar mal estos datos:

- **El "TTFF" que imprime el sketch no es de arranque en frío** salvo que el módulo haya estado sin
  alimentación —incluida su batería de respaldo— varias horas. Resetear solo el ESP32 deja al GPS con
  sus efemérides: es un *hot start* y da fracciones de segundo que no significan nada. El sketch ahora
  lo advierte solo.
- **HDOP 5.0 es mediocre, pero es geometría, no el módulo:** ve 14 satélites y usa 4–5 porque desde
  una ventana media bóveda está tapada. En campo abierto usará 8–12 y bajará a ~1.

Sketch reutilizable en **`Firmware/Test_GPS/`**. Separa los modos de falla en vez de dar un
sí/no: sin caracteres → cableado o baudaje; caracteres con basura → baudaje; tramas OK con 0
satélites → antena o cielo; satélites vistos pero no usados → falta cielo (mirar SNR, se necesitan
~35 dB-Hz); fix → cerrado.

### 7.5 🟡 Pendientes no técnicos

- **Pedir la asignación de frecuencia a LASC.** Dos asignaciones. Bloquea ~650 MXN de compras y no
  depende de nadie más del equipo. **Es lo que más conviene hacer primero.**
- **Pedir al equipo del cohete: Fs, rango ±g y configuración del DLPF de su computadora de vuelo.**
  Sin eso no se sostiene el argumento contra la objeción de "duplicación" (ver §8).
- **Resolver la altura de 105 mm** contra placas de 100 mm.
- **Ratificar con el grupo el retiro del piezo.** Entró a petición suya; la decisión final es de
  equipo y hoy está aplicada pero no aprobada.
- Comprar: microSD (ALTA), lámina rígida de 1 mm + soldadura sin plomo (ALTA), fabricación de los
  2 PCB (ALTA), segundo MPU6050, separadores M2.5, tira hembra torneada.

---

## 8. La objeción del equipo, y la respuesta acordada

**Objeción:** el cohete ya tiene su propia computadora de vuelo (SRAD) → parece duplicación.

**Respuesta:** no duplica física, duplica *narrativa*. Duplicar un **instrumento** es normal;
duplicar un **entregable** es lo que mata una propuesta. Dos argumentos concretos:

1. La FC del cohete mide el **fuselaje**. IGNIS-1 mide **dentro de la carga útil, a través de su
   montaje**. La razón entre ambas señales es la **transmisibilidad**, un dato que hoy el equipo de
   cohete *estima* en vez de medir.
2. Si la FC muestrea a ~100 Hz con DLPF ancho, sus datos arriba de 50 Hz están **aliaseados**.
   ⚠️ **Esto no se puede afirmar hasta tener los parámetros de la FC** (§7.5).

**Ninguno de los dos argumentos dependía del piezo**, así que el retiro no debilita la respuesta.

**Alternativas que el grupo propuso y se descartaron, con su razón** (para no re-litigarlas):

- **Cosecha con LTC3588 como sistema de energía.** ~2 mJ en todo el vuelo contra 40 mJ de un paquete
  LoRa. Además el LTC3588 necesita cargar su cap de entrada a ~4 V antes de habilitar salida: con
  corrientes de µA **podía no encender nunca** en 3 minutos — el modo de falla del MQ-135 otra vez.
  Sourcing (Analog Devices, MSOP-10) fuera de calendario. Se rescató como **medición pasiva**, que
  fue el bloque piezo — **y ese bloque también se retiró el 2026-07-30**, por calendario de
  fabricación mecánica, no por física. Ver `BOM_Sin_Piezo.md`.
- **AeroRelay (CanSat como repetidor LoRa).** Duplica la misión secundaria obligatoria, necesita un
  nodo terrestre a kilómetros con permisos, y en terreno plano como Iacanga el enlace directo **no
  falla** → la comparación no muestra nada sin degradar el directo a propósito.

---

## 9. Trampas conocidas — leer antes de tocar nada

### KiCad por script

- **Usar un escáner de paréntesis balanceados que devuelva offsets de bytes + splicing de strings.**
  Nunca regex de bloques por texto (se desincroniza y corrompe), nunca re-serializar el árbol.
- **⚠️ La trampa más cara:** para insertar un nodo al nivel superior de un `.kicad_sch`, **no anclar
  con `raw.rfind("\t(embedded_fonts")`**. Ese token **también aparece anidado dentro de cada
  definición de `lib_symbols`**, y un patrón de un tab coincide con el final de uno de tres. El nodo
  termina dentro de un símbolo de librería y **KiCad descarta la hoja completa en silencio**: todos
  sus componentes desaparecen del netlist, sin error ni exit code, y el balance de paréntesis sigue
  en cero. Anclar al final del último nodo de la raíz y verificar que la indentación es **un solo
  tab**.
- **Verificar SIEMPRE con diff de netlist antes/después**, no solo con ERC. Ese diff es lo único que
  detectó el bug anterior.
- **⚠️ Un footprint de la librería estándar puede numerar distinto que el símbolo del proyecto.**
  KiCad trae `RF_Module:HOPERF_RFM9XW_SMD` para el RFM95W, con la geometría correcta, pero **numera
  según el datasheet**: la columna derecha va 16 arriba → 9 abajo. El símbolo `IGNIS1:LoRa_RFM65W`
  usa una convención **posicional**: 9 arriba → 16 abajo. Asignarlo tal cual pondría **+3V3 en el pad
  DIO4**, **GND en el pad DIO1** y la antena en DIO2, dejando el módulo sin alimentación: **lo
  destruye**. Por eso existe `IGNIS1:RFM95W_SMD_IGNIS1`, misma geometría con la columna derecha
  renumerada.
  **Regla general: al reasignar un footprint, verificar el mapeo pin a pin contra el pinout físico,
  no solo que el netlist no cambie.** El netlist queda idéntico porque compara números de pin, no
  funciones — no detecta este error en absoluto.
- **⚠️ Al copiar un proyecto para crear otro, regenerar el UUID de la hoja raíz.** El `.kicad_pro`
  guarda el UUID de la raíz en **dos** lugares (`schematic.top_level_sheets[0].uuid` y `sheets[0][0]`),
  y tiene que coincidir con el `(uuid ...)` del `.kicad_sch` raíz **y** con el primer elemento de
  todas las rutas de `(instances)` de las hojas hijas. Si no coincide, KiCad muestra al abrir *"An
  error was found when loading the schematic that has been automatically fixed"*, reescribe las rutas
  de instancia en memoria… **pero nunca reconcilia el `.kicad_pro` con el `.kicad_sch`, así que el
  diálogo vuelve para siempre por más que guardes.**
  Fue exactamente lo que pasó aquí: `placa_sensores`, `placa_poder_cerebro` y `placa_unificada`
  salieron de la misma plantilla y **los tres declaraban el mismo UUID de raíz** `c028edc6…`, mientras
  cada esquemático se identificaba con otro. La placa A hasta tenía listada `e43abde8`, una hoja de la
  placa B. Corregido el 2026-07-30: cada proyecto usa ahora su propio UUID, consistente en los tres
  lugares y distinto del otro.
  Comprobación rápida: el UUID de `top_level_sheets` del `.kicad_pro` debe ser igual al `(uuid ...)`
  de la raíz. **Ni el ERC ni el netlist ni `kicad-cli` detectan esta inconsistencia** — solo la GUI.
- Los `lib_symbols` son **por archivo**: una hoja nueva necesita que se le copien los símbolos que
  usa desde otra hoja.
- Una hoja jerárquica cuyas conexiones son **todas global labels no necesita pines jerárquicos** —
  el injerto en la raíz es solo el nodo `(sheet ...)` con Sheetname/Sheetfile.
- **T-junctions sin dot:** wires generados por script que forman una T **no crean junction
  automáticamente** → ramas eléctricamente aisladas que el ERC no siempre marca.
- Copiar un `.kicad_pcb` fuera del directorio del proyecto para compararlo hace que el DRC no
  encuentre la librería `IGNIS1` y reporte 6 `lib_footprint_issues` **falsos**.
- No hay CLI de esquemático → PCB: **F8 es manual, en la GUI.**

### Pandoc / `build_pdf.sh`

- **Toma el título del PDF del primer encabezado `#` y lo borra del cuerpo.** Un documento que
  arranca con un H1 de sección queda titulado con el nombre de esa sección. El `title:` del
  frontmatter YAML **se ignora**. Convención: primer H1 = título real, secciones en `##`.
- Los emoji sin fuente instalada rompen la compilación.
- Las tablas anchas se desbordan de la página.

### Terminal

Tras un `stty raw` para hablar con el ESP32 por serial, **Enter manda `^M`** y parece que la terminal
se rompió. Arreglo: `Ctrl+J`, luego `stty sane`.

---

## 10. Cómo verificar que nada se rompió

```bash
# Firmware — debe compilar en ~30 % flash / 8 % RAM
arduino-cli compile --fqbn esp32:esp32:esp32 Firmware/Vuelo_Dinamica/

# ERC de ambas placas — debe dar 0 errores
kicad-cli sch erc KiCad/IGNIS-1/placa_poder_cerebro/placa_poder_cerebro.kicad_sch
kicad-cli sch erc KiCad/IGNIS-1/placa_sensores/placa_sensores.kicad_sch

# Netlist, para diff antes/después de cualquier edición por script
kicad-cli sch export netlist --output /tmp/antes.net <hoja raíz>

# PDF de un documento
cd Documentation && ./build_pdf.sh Experimento_v3_Dinamica.md
```

⚠️ **Gotcha de `kicad-cli`:** reporta `unrouted=0` cuando al PCB le falta la tabla de nets. Un cero
ahí **no significa que esté ruteado**.

**Línea base de ERC medida el 2026-07-30** (no la de documentos previos, que estaba desfasada):

| Placa | Errores | Warnings | Desglose |
|---|---|---|---|
| A — poder + cerebro | **0** | 49 | 34 `lib_symbol_mismatch` · 14 `endpoint_off_grid` · **1 `unconnected_wire_endpoint`** |
| B — sensores | **0** | **42** | 22 `endpoint_off_grid` · 18 `lib_symbol_mismatch` · 2 `isolated_pin_label` |

`lib_symbol_mismatch` y `endpoint_off_grid` son ruido preexistente y no bloquean.

La placa B bajó de 58 a 42 warnings al retirarse el piezo (se fueron 18 `endpoint_off_grid` de sus
wires). Los **2 `isolated_pin_label` nuevos son esperados**: son `PZ1_V` y `PZ2_V` convertidos en
nets de un solo nodo sobre `J50.5` y `J50.2`, o sea las dos líneas de reserva. **La placa A no se
tocó** y su cifra es idéntica a la línea base.

> ⚠️ **El `unconnected_wire_endpoint` de la placa A sí merece revisión.** Es un tramo horizontal de
> 3.81 mm con un símbolo `+3V3` (`#PWR_BP1_D01`) en un extremo y **el otro extremo al aire**, en la
> **hoja raíz** de `placa_poder_cerebro`. Eléctricamente es inocuo —un stub sin destino no crea net—
> pero puede ser el residuo de una conexión que se pretendía hacer y no aterrizó. Revisar en la GUI.
> No aparece en la lista de "warnings preexistentes" que citan los documentos anteriores, así que
> **no está claro cuándo entró**: el commit del piezo solo tocó dos etiquetas globales de esa hoja,
> en coordenadas distintas.

---

## 11. Decisiones que necesitan a un humano

Un asistente **no** debe resolver estas por su cuenta:

1. **La frecuencia de radio.** Depende de una respuesta de los organizadores de LASC.
2. **La altura de 105 mm** contra placas de 100 mm. Puede obligar a rediseñar las placas y es
   decisión de equipo.
3. **Accesibilidad de la batería** (GEN 4.3.2): cumplir implica sacarla del núcleo del sándwich, lo
   que deshace una decisión central del rediseño v2. Es un intercambio, no un bug.
4. **Mergear `cumplimiento-lasc-y-tht` a `main`.** Hay una regla de colaboración del equipo:
   **una placa por persona**, para no pisarse en los archivos de KiCad.

---

## 12. Qué cambió el 2026-07-30

Dos sesiones el mismo día. La primera quedó en el commit `84ab43b`; **la segunda está sin
commitear**.

### 12.1 Primera sesión — commit `84ab43b`

Corrección del perfil de alturas, el montaje del piezo y la definición de energía. Hallazgos, en
orden de importancia:

1. El perfil de altura libre estaba mal en **los dos** documentos mecánicos, por razones distintas
   que se acumulaban hasta 3.4 mm, siempre en dirección insegura. **El DevKit no cabe donde está.**
   Sigue sin resolverse — ver §7.1.
2. El disco piezo de **Ø27 no cabe** acostado.
3. La §2.3 anterior describía un montaje **físicamente imposible** (disco de 27 mm sobre una tira de
   6 mm).
4. `analisis_vuelo.py` **nunca lee el CSV**. Sigue sin resolverse — ver §7.2.

### 12.2 Segunda sesión — retiro del piezo, SIN COMMITEAR

| Archivo | Cambio |
|---|---|
| `placa_sensores.kicad_sch` | **Retirado el nodo `(sheet)` de `sub_piezo`** (39 líneas). Diff de netlist verificado: desaparecen exactamente `C50–C53`, `D10–D17`, `J3`, `J4`, `R50–R53` y nada más |
| `Vuelo_Dinamica.ino` | Podado el bloque piezo: `PZ_C_MED`, `PZ_TAU_EF`, `PZ_DIV`, `MS_PIEZO`, pines, muestreo, atenuación del ADC, cabecera y diagnóstico. **CSV de 17 → 15 columnas** |
| `Experimento_v3_Dinamica.md` | **NUEVO documento maestro** |
| `Experimento_v2_Dinamica_y_Piezo.md` | Marcado ⛔ superado |
| `BOM_Sin_Piezo.md` | **NUEVO**: registro del retiro, verificación y revert |
| `Propuesta_Experimento_v2.md` | Entregables 5–7 sustituidos, §4 reformulada, costos y estado al día |
| `Rediseno_v2_Dinamica.md` | Renglón del disco piezo marcado como retirado |
| `HANDOFF.md` | Este documento |

**Lo que quedó pendiente de esa sesión:**

1. ⚠️ **El firmware no se compiló** — `arduino-cli` no estaba instalado. Solo verificación estática
   (balance de llaves, coincidencia de especificadores `printf` con argumentos, cero referencias
   colgantes).
2. ⚠️ **Falta F8 en la placa B** para bajar el retiro al `.kicad_pcb`.
3. **El grupo no ha ratificado el retiro.**

**Corrección de un error propio de esa sesión, por si aparece en algún borrador:** se afirmó primero
que las señales de piezo *no* cruzaban `J50`. Es falso — iban por `J50.5` y `J50.2` hasta GPIO35/36.
El netlist lo desmintió antes de que el error llegara a ningún documento final.

### 12.3 Tercera sesión — UUID de proyecto y hallazgo del ruteo perdido

**Verificado lo que la sesión anterior dejó pendiente:** el firmware **compila** (29 % flash / 8 %
RAM), el ERC de la placa B da 0 errores y 42 warnings como se reportó, y el ERC de la placa A quedó
idéntico a la línea base — o sea la afirmación de "no toqué la placa A" se sostiene. Los 2
`isolated_pin_label` nuevos de la placa B son `PZ1_V` y `PZ2_V`, las líneas de reserva dejadas a
propósito. **F8 corrido en ambos PCB:** entraron `R30` (placa A) y `C41` + `U25` (placa B).

**Arreglado el diálogo de "error automatically fixed"** que salía al abrir cualquiera de las dos
placas: era el desajuste de UUID de raíz entre `.kicad_pro` y `.kicad_sch` descrito en §9. Netlists
idénticos y ERC sin cambios tras la corrección.

**Hallazgo mayor: las dos placas perdieron su ruteo en `456c74d` y nadie lo notó.** Ver §7.0. La
tabla de estado de este documento decía "placa A colocada y ruteada" y era falso; corregido.

**Método que funcionó, por si se repite el problema:** dejar que **KiCad haga su propia reparación**
y luego leer el diff. Dos hipótesis previas —páginas faltantes en `sheet_instances`, y un modelo
equivocado del UUID de raíz— resultaron **falsas**, y el diff de KiCad apuntó directo a la causa
real. Más barato que seguir deduciendo desde el archivo.
