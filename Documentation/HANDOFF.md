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
2. `Documentation/Experimento_v2_Dinamica_y_Piezo.md` — **el documento maestro del experimento**.
   Qué se mide, el bloque piezo, mapa de pines, BOM completo, plan de pruebas.
3. `KiCad/IGNIS-1/docs/Rediseno_v2_Dinamica.md` — diseño mecánico y reparto de placas.
4. `Documentation/Cumplimiento_LASC_SCSM.md` — auditoría de las 96 cláusulas del reglamento.
5. Solo si se toca firmware: `Firmware/Vuelo_Dinamica/README.md` y el `.ino`.

**Regla que evita el 80 % de los errores en este repo:** hay muchos directorios obsoletos.
Ver §6 antes de abrir cualquier archivo de KiCad.

---

## 1. El proyecto en una página

**IGNIS-1** es un CanSat que vuela en la **Latin American Space Challenge (LASC), 2–5 de septiembre
de 2026**, en Iacanga, Brasil, dentro del cohete de la misión ID 22 del mismo equipo.

Se rige por el **Satellite Challenge Standards Manual, Edición 7 Revisión 2** (efectivo 27 jun 2026;
copia local en `~/Downloads/`). Form factor **1C: Ø 66 mm × 105 mm, 200–400 g**.

**El experimento a bordo mide dos cosas encadenadas:**

1. **El ambiente vibratorio** que recibe la carga útil: espectro de vibración del quemado, choque de
   eyección y de apertura de paracaídas, oscilación y giro en descenso. Dos acelerómetros a 500 Hz.
2. **Cuánta energía eléctrica** produce un cosechador piezoeléctrico expuesto a ese ambiente. Dos
   voladizos sintonizados a frecuencias distintas (~80 y ~200 Hz).

El valor científico está en el **encadenamiento**: el espectro es la variable independiente, la
energía la dependiente, y entre las dos hay un modelo físico que se valida. Se publica la predicción
de antemano (~2 mJ en todo el vuelo, contra ~40 mJ que cuesta un solo paquete LoRa) y se mide.
**Validar el modelo es resultado positivo aunque el número salga chico**, y por eso este experimento
no puede "fallar" como falló el anterior.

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
| Definición del experimento | 🟢 Cerrada | Confirmada por el equipo 2026-07-29 |
| Firmware de vuelo | 🟢 Compila | 30 % flash, 8 % RAM. Sin probar en hardware con piezos |
| Script de análisis | 🔴 **Incompleto** | **Ignora el CSV por completo → la mitad piezo no tiene análisis.** Ver §7.2 |
| Esquemáticos (ambas placas) | 🟢 ERC 0 errores | 49 y 58 warnings, casi todos ruido. **1 stub `+3V3` al aire en la placa A** — ver §10 |
| PCB placa A (poder + cerebro) | 🟡 Colocada y ruteada | **Pero la validación de alturas era contra un perfil equivocado.** Ver §7.1 |
| PCB placa B (sensores) | 🔴 **Sin colocar** | Los 16 footprints están estacionados fuera del contorno (x 175–350) |
| Bloque piezo en el PCB | 🔴 **No existe** | `sub_piezo.kicad_sch` está hecho, pero falta F8 para bajarlo al PCB |
| Voladizos piezo | 🔴 Sin fabricar | Diseño cerrado (§2.3 del doc maestro). Faltan las compras |
| Cumplimiento LASC | 🟡 8 incumplimientos | 1 corregido, 7 abiertos. Ver §5 |
| Compra de radios | ⛔ **BLOQUEADA** | Frecuencia sin coordinar con LASC. Ver §5 |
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
| Contenido | ESP32 DevKit, TPS63020, LoRa RFM95, microSD, SMA, buzzer, LEDs, RBF | 2 × MPU6050, BME280, GPS NEO-6M, TP4056, bloque piezo, switch |
| Componentes | 21 | 28 |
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
| Buzzer | 25 | **Piezo canal 1** | **35** (ADC1_CH7) |
| GPS_TX → RX2 | 16 | **Piezo canal 2** | **36** (ADC1_CH0) |
| LED status | 4 | Libres | 21, 22, 34, 39 |

GPIO35 y 36 son *input-only* y sin pull-up interno: entradas analógicas limpias.

### 3.4 El bloque piezo

Por canal: `piezo → puente Schottky 4× 1N5819 → C_med 220 µF → divisor 1M/1M → ADC`, con 100 nF a la
salida del divisor.

**El disco piezo no viene con trampolín — hay que armarlo.** Es un disco de latón de ~0.25 mm con
cerámica pegada de fábrica **en una sola cara**. El diseño usa **el disco mismo como viga**
(no hay shim aparte) y **discos de Ø20 mm, no Ø27**: acostado, el de 27 mm se pasa 4.6 mm del tubo.

Todo el detalle de armado —escuadra en L, prensado de la raíz sin taladrar el disco, epóxica y
adhesivos prohibidos, sintonía por masa punta— está en **§2.3 del documento maestro**. No re-derivar.

---

## 4. Definiciones del experimento que no se deben confundir

Esto se corrigió el 2026-07-30 tras una objeción externa, y es la clase de error que un juez detecta
en diez segundos. Hay **tres energías** y **solo una se mide**:

| Símbolo | Qué es | ¿Se mide? |
|---|---|---|
| `E_mec` | Energía mecánica que entra al voladizo | No |
| `E_gen` | Energía eléctrica que sale de la cerámica | No |
| **`E_alm`** | **Energía eléctrica neta almacenada en `C_med`** = ½·C·V² | **Sí** |

`E_alm ≤ E_gen ≤ E_mec`. **Nunca llamarle "energía cosechada" a secas.**

**Y eso refuerza la conclusión, no la debilita:** `E_alm` es cota inferior de lo generado **y cota
superior de lo entregable a una carga real** (cualquier regulador añade pérdidas y umbral de
arranque). Los 2 mJ son el mejor caso, así que "el piezo no puede alimentar un CanSat" **no depende
del balance de pérdidas**.

Dos fuentes de error, en orden de peso:

1. **Tolerancia de `C_med`: ±20 %**, y entra directo y completo en `E_alm`. Pesa más que cualquier
   pérdida del circuito. → **medir C por unidad** y escribir el valor real en el firmware.
2. **Fuga.** Tiene **dos caminos en paralelo**: el divisor (2 MΩ × 220 µF = 484 s) y la **fuga propia
   del electrolítico**, del mismo orden o mayor a 4 V. Por eso 484 s es solo cota superior y `τ_ef`
   **se mide**, no se calcula.

Ambos valores viven en `PZ_C_MED` y `PZ_TAU_EF` del firmware y se copian a la cabecera del CSV, para
que el archivo de vuelo sea autocontenido.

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
KiCad/IGNIS-1/placa_poder_cerebro/     ← PLACA A. Colocada y ruteada
    placa_poder_cerebro.kicad_sch      raíz jerárquica
    sub_cerebro.kicad_sch  sub_energia.kicad_sch  sub_rf.kicad_sch
KiCad/IGNIS-1/placa_sensores/          ← PLACA B. Sin colocar
    placa_sensores.kicad_sch
    sub_sensores.kicad_sch  sub_carga.kicad_sch  sub_piezo.kicad_sch  ← el piezo vive aquí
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
| `Documentation/Experimento_Dinamica_Vuelo.md` | v1 del experimento, **anterior al piezo**. Útil para el diseño del firmware, superado en lo demás |
| `Documentation/Propuesta_Experimento_Dinamica.md` | v1 de la propuesta, superada por `Propuesta_Experimento_v2.md` |
| `KiCad/IGNIS-1/docs/Split_2_Placas.md` | v1 del split. **Su tabla de alturas está marcada como errónea** |

### Documentos vigentes, por propósito

| Archivo | Para qué |
|---|---|
| `Experimento_v2_Dinamica_y_Piezo.md` | **Documento maestro.** Experimento, piezo, pines, BOM, pruebas |
| `Propuesta_Experimento_v2.md` | Propuesta breve y no técnica, para asesores y jueces |
| `Cumplimiento_LASC_SCSM.md` | Auditoría de las 96 cláusulas |
| `Resumen_Cumplimiento_para_Grupo.md` | Versión condensada de lo anterior, para reuniones |
| `Rediseno_v2_Dinamica.md` | Mecánica, reparto de placas, perfil de alturas |
| `build_pdf.sh` | Genera los PDF. Uso: `./build_pdf.sh Archivo.md` |

---

## 7. Trabajo pendiente, en orden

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

### 7.2 🔴 Análisis del piezo — no existe

`Firmware/Vuelo_Dinamica/analisis_vuelo.py` **ignora el CSV por completo**: el docstring anuncia
`analisis_vuelo.py vuelo000.bin [vuelo000.csv]` pero `sys.argv[2]` no se lee nunca. El `.bin` a
500 Hz solo trae acelerómetros; `pz1_V`, `pz2_V`, `HR_pct`, presión y GPS viven **solo en el CSV**.

Falta:

1. Parser del CSV **incluyendo las líneas `#` de cabecera**, de donde salen `C_med`, el divisor y
   `τ_ef` de esa unidad. No hardcodear: eso es lo que hace autocontenido al archivo.
2. `E_alm(t) = ½·C_med·V²` y la energía que **entró** al capacitor:
   `E_in(t) = ∫ V·(C_med·dV/dt + V/R_ef) dt`, con `R_ef = τ_ef / C_med`.
   ⚠️ `dV/dt` numérico sobre 20 Hz con ruido de ADC: **suavizar antes de derivar** (Savitzky-Golay
   o media móvil) o el término de fuga se ahoga en ruido.
3. Energía acumulada **por fase** (BOOST / COAST / DESCENSO). El total solo no responde nada.
   Requiere alinear los tiempos de fase del `.bin` con la marca de tiempo del CSV — **relojes
   distintos**.
4. Modelo de cosecha para el entregable 6: espectro medido → `E_alm` predicha (con V_f del puente y
   fuga) → contra la medida. Hoy no existe en código.
5. Lámina `piezo.png` y renglones de `resumen.txt`.
6. Seguir corriendo **sin CSV**, saltándose la sección piezo sin reventar.

~150 líneas. Los puntos 1–3 se pueden escribir y validar **ya** contra un CSV sintético (rampa RC
conocida → verificar que la integral recupera la energía inyectada), sin esperar al shake test.

### 7.3 🔴 Colocar y rutear la placa B

Los 16 footprints están estacionados fuera del contorno (x 175–350); solo los 6 barrenos están
dentro. Además:

- Los componentes del piezo **no están en el `.kicad_pcb`** — falta **F8** tras crear
  `sub_piezo.kicad_sch`.
- `R20`/`R21` siguen como **SMD 0805** en el PCB pese al cambio a THT del esquemático.
- F8 debe correrse con **"Replace footprints with those specified in the schematic" ENCENDIDO** y
  **"delete footprints with no symbol" APAGADO**.
- Zona libre por canal piezo: **20 × 20 mm en planta, 22 mm de alto**, centro a **±9.9 mm de la línea
  central**, y **fuera de las bandas de U21/U25** (Y = 33 y 67, posición obligatoria).
- En placa A falta F8 también, y **voltear C30 y C31 al frente**.

### 7.4 🟡 Compuertas antes de fabricar

| Compuerta | Cómo | Por qué |
|---|---|---|
| GPS con fix real a **3.3 V** | Protoboard | Se eliminó el riel de +5 V; el bring-up solo verificó NMEA sin antena |
| Primer modo de la placa **> 400 Hz** | Golpe seco a la placa montada + FFT del propio MPU | Si la placa resuena en la banda de interés, se mide el PCB en vez del cohete |
| Pull-ups del GY-521 | Multímetro, SDA→VCC | `R20`/`R21` están **DNP** asumiendo que el módulo ya los trae |
| `C_med` y `τ_ef` por canal | LCR / descarga; y decaimiento de 10 min | Dominan el error de la energía. Ver §4 |

### 7.5 🟡 Pendientes no técnicos

- **Pedir la asignación de frecuencia a LASC.** Dos asignaciones. Bloquea ~650 MXN de compras y no
  depende de nadie más del equipo. **Es lo que más conviene hacer primero.**
- **Pedir al equipo del cohete: Fs, rango ±g y configuración del DLPF de su computadora de vuelo.**
  Sin eso no se sostiene el argumento contra la objeción de "duplicación" (ver §8).
- **Resolver la altura de 105 mm** contra placas de 100 mm.
- Comprar: microSD (ALTA), lámina rígida de 1 mm + soldadura sin plomo (ALTA), fabricación de los
  2 PCB (ALTA), segundo MPU6050, separadores M2.5, tira hembra torneada, bloque piezo completo.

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

**Alternativas que el grupo propuso y se descartaron, con su razón** (para no re-litigarlas):

- **Cosecha con LTC3588 como sistema de energía.** ~2 mJ en todo el vuelo contra 40 mJ de un paquete
  LoRa. Además el LTC3588 necesita cargar su cap de entrada a ~4 V antes de habilitar salida: con
  corrientes de µA **podía no encender nunca** en 3 minutos — el modo de falla del MQ-135 otra vez.
  Sourcing (Analog Devices, MSOP-10) fuera de calendario. **Se rescató como medición pasiva**, que es
  el bloque actual.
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
cd Documentation && ./build_pdf.sh Experimento_v2_Dinamica_y_Piezo.md
```

⚠️ **Gotcha de `kicad-cli`:** reporta `unrouted=0` cuando al PCB le falta la tabla de nets. Un cero
ahí **no significa que esté ruteado**.

**Línea base de ERC medida el 2026-07-30** (no la de documentos previos, que estaba desfasada):

| Placa | Errores | Warnings | Desglose |
|---|---|---|---|
| A — poder + cerebro | **0** | 49 | 34 `lib_symbol_mismatch` · 14 `endpoint_off_grid` · **1 `unconnected_wire_endpoint`** |
| B — sensores | **0** | 58 | 40 `endpoint_off_grid` · 18 `lib_symbol_mismatch` |

`lib_symbol_mismatch` y `endpoint_off_grid` son ruido preexistente y no bloquean.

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

## 12. Qué cambió el 2026-07-30 (la sesión más reciente)

Por si el `git log` todavía no lo refleja — **estos cambios están sin commitear**:

| Archivo | Cambio |
|---|---|
| `Experimento_v2_Dinamica_y_Piezo.md` | §1.1 nueva con la distinción `E_alm`/`E_gen`/`E_mec` y el argumento de doble cota · §2.1 con la tolerancia de `C_med` · nota de fuga reescrita (dos caminos, `τ_ef` medido) · entregables 5–7 reformulados · §2.3 **reescrita completa** (disco = viga, Ø20, escuadra en L, adhesivos) · §6 con la integral de corrección · §7 con dos pruebas de calibración nuevas · BOM actualizado |
| `Vuelo_Dinamica.ino` | `PZ_TAU_EF` nuevo · comentarios de `E_alm` con la cadena de desigualdades · cabecera del CSV con `τ_ef` y ambos marcados como MEDIDOS · diagnóstico serial etiquetado `E_alm` |
| `Rediseno_v2_Dinamica.md` | §2.0 nueva con el **perfil de alturas corregido** y §2.0.1 con el hallazgo del DevKit |
| `Split_2_Placas.md` | Su tabla de alturas marcada como **⛔ ERRÓNEA** |
| `HANDOFF.md` | Este documento |

**Hallazgos de esa sesión, en orden de importancia:**

1. El perfil de altura libre estaba mal en **los dos** documentos mecánicos, por razones distintas
   que se acumulaban hasta 3.4 mm, siempre en dirección insegura. **El DevKit no cabe donde está.**
2. El disco piezo de **Ø27 no cabe** acostado; hay que comprar Ø20.
3. La §2.3 anterior describía un montaje **físicamente imposible** (disco de 27 mm sobre una tira de
   6 mm).
4. `analisis_vuelo.py` **nunca lee el CSV** → la mitad piezo del experimento no tiene análisis.
