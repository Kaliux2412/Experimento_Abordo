# Experimento abordo: Caracterización dinámica del vuelo (IGNIS-1 "caja negra")

**Fecha:** 2026-07-28 · **Ventana de implementación:** 2 semanas (cierre ~11 de agosto)
**Competencia LASC:** 2–5 de septiembre de 2026
**Hardware nuevo requerido: NINGUNO.** Todo el experimento es firmware + análisis de datos.

---

## 1. Objetivo científico

Convertir el CanSat en la **caja negra instrumentada del vuelo completo**: medir y reconstruir
el ambiente dinámico que experimenta una carga útil en un cohete de la misión 22 (apogeo ~1000 m),
desde la rampa hasta el aterrizaje.

**Preguntas que responde el experimento:**

1. ¿Qué **espectro de vibración** ve la carga útil durante el boost? (firma estructural del cohete)
2. ¿Cuál es el **perfil de aceleración** real: despegue, burnout, coast, apogeo?
3. ¿Qué **choque mecánico** produce la eyección y la apertura del paracaídas? (dato que casi
   ningún equipo mide y que le sirve directamente al equipo del cohete para diseñar sujeciones)
4. ¿Cómo se comporta el **descenso**: tasa de caída real, oscilación pendular, spin?

**Entregables LASC:**

- Perfil g completo del vuelo (gráfica aceleración vs tiempo, anotada por fases).
- Espectrograma de vibración del boost (FFT) con frecuencias dominantes identificadas.
- Choque de eyección/apertura en g y duración (ms).
- Tasa de descenso (baro) + frecuencia de oscilación pendular (gyro) → desempeño del paracaídas.
- La **misión secundaria se conserva intacta**: RSSI + pérdida de paquetes vs altitud
  (número de secuencia en cada paquete; `RX_GroundStation.ino` ya lo calcula).
- **Temperatura, humedad y presión del aire** — el objetivo mínimo de misión de SAT 1.1.2. El
  experimento de dinámica es la misión ampliada que la norma permite explícitamente
  (*"can be the sole mission or part of a larger and more complex mission"*).

**Narrativa para los jueces:** antes de poner cualquier sensor científico en un cohete hay que
conocer el ambiente que lo va a sacudir. IGNIS-1 caracteriza ese ambiente y entrega al equipo
del cohete datos de carga dinámica que no tenía.

---

## 2. Fases del vuelo y qué se mide en cada una

```
PAD ──> BOOST ──> COAST ──> APOGEO/EYECCIÓN ──> DESCENSO ──> ATERRIZAJE
```

| Fase | Duración típica | Fenómeno a capturar | Sensor dominante |
|---|---|---|---|
| PAD (armado) | minutos | baseline, bias, GPS fix | todos |
| BOOST | 2–4 s | aceleración axial + **vibración del motor** | MPU6050 alta tasa |
| COAST | ~10–15 s | desaceleración aerodinámica, apogeo | MPU6050 + BME280 |
| EYECCIÓN | <100 ms | **choque** (pico g, duración) | MPU6050 |
| DESCENSO | ~2–3 min | tasa de caída, péndulo, spin | BME280 + gyro |
| ATERRIZAJE | impacto | g de impacto, posición final | MPU6050 + GPS + buzzer |

Notas de física del vuelo:

- Durante el ascenso el CanSat va **dentro del fuselaje**: el baro mide la presión de la bahía
  (con lag por los vents). El perfil de ascenso se reconstruye con el **IMU**; el baro manda
  a partir de la eyección.
- Oscilación pendular esperada con línea de ~1–2 m: `f = (1/2π)·√(g/L)` ≈ **0.35–0.5 Hz**.
  El gyro la ve directo; es la validación más fácil en pruebas de suelo (columpiar de una cuerda).

---

## 3. Configuración de sensores

### MPU6050 (el instrumento principal)

| Parámetro | Valor | Por qué |
|---|---|---|
| Rango accel | **±16 g** (`MPU6050_RANGE_16_G`) | boost puede llegar a 5–10 g; margen para choques |
| Rango gyro | **±2000 °/s** (`MPU6050_RANGE_2000_DEG`) | spin de eyección puede ser violento |
| DLPF | **184 Hz** (`MPU6050_BAND_184_HZ`) | anti-alias para muestreo a 500 Hz (Nyquist 250) |
| Tasa de muestreo | **500 Hz** | ver presupuesto abajo; 1 kHz es stretch goal |
| Calibración | offsets en PAD (rutina de `Test_Protoboard.ino` ya existe) | bias fuera antes de armar |

- Lectura por **burst de 14 registros** (0x3B–0x48) en una sola transacción I²C, **no**
  `getEvent()` de Adafruit (demasiado overhead por muestra a 500 Hz). A 400 kHz un burst de
  14 bytes toma ~0.4 ms → 500 Hz deja >75 % de holgura.
- El I²C cruza el bus J50 entre placas: 11 mm de sandwich, sin problema a 400 kHz
  (pull-ups R20/R21 ya existen).
- **Saturación a ±16 g no es fallo, es dato**: se reporta % de muestras saturadas por fase.
  Si el boost clipea, el pico real se acota por integración de velocidad.

### BME280 (altímetro **y sensor del objetivo mínimo de misión**)

> ⚠️ **Obligatorio (corregido 2026-07-29):** **LASC SCSM Ed 7 R02, SAT 1.1.2** exige que la misión
> recolecte al menos **temperatura, humedad y presión del aire**, y **GEN 4.1.2** lo vuelve
> obligatorio. El firmware configuraba la humedad en el BME280 pero **nunca la leía ni la
> registraba** → el objetivo mínimo no se cumplía. Ya se corrigió: `humRel` se lee 1 de cada 20
> lecturas de barómetro (**~1.25 Hz**, para no apretar el presupuesto de 2000 µs que ya consumen los
> dos MPU y el par presión+temperatura) y se registra en la columna `HR_pct` del CSV. La norma
> admite *"stored on-board or transmitted by radio"*, así que el CSV en la microSD basta.

- Modo normal, oversampling presión ×4, IIR ×2 → lectura a **25 Hz**.
- Humedad relativa a ~1.25 Hz → columna `HR_pct`.
- Altitud por fórmula barométrica contra presión de referencia capturada en PAD
  (no usar 1013.25 fijo: el campo de lanzamiento no está al nivel del mar).
- Velocidad vertical = derivada de altitud con filtro (mediana de 5 + media móvil).

### GPS NEO-6M

- 1 Hz, igual que ahora. Log de lat/lon/alt/sats. Rol: trayectoria gruesa + recuperación.

---

## 4. Presupuesto de datos y formato de registro

### Tasas

| Flujo | Tasa | Tamaño/registro | Throughput |
|---|---|---|---|
| IMU (binario) | 500 Hz | 20 B | 10 KB/s |
| Baro (binario) | 25 Hz | 12 B | 0.3 KB/s |
| GPS + estado (CSV legible) | 1 Hz | ~80 B | 0.1 KB/s |

30 min encendido (pad + vuelo + espera) ≈ **19 MB**. Cualquier microSD sobra.

### Por qué binario y no CSV para el IMU

A 500 Hz, formatear CSV con floats consume más CPU que la propia lectura I²C y triplica el
tamaño. El registro binario es de **tamaño fijo** → un script Python de ~20 líneas lo decodifica
(se entrega junto con el firmware, sección 7). El log de 1 Hz sí queda en CSV legible para
inspección rápida en campo.

### Formato del registro IMU (20 B, little-endian)

```
uint32  t_ms        millis() del ESP32
int16   ax,ay,az    crudos del MPU (LSB; escala 2048 LSB/g @ ±16g)
int16   gx,gy,gz    crudos (16.4 LSB/(°/s) @ ±2000)
uint8   estado      fase de vuelo (enum)
uint8   flags       bit0: saturación accel, bit1: hueco de muestreo, bit2: baro nuevo
```

Registro baro (12 B): `uint32 t_ms · float presion_Pa · int16 T_centi°C · uint16 reservado`.

Los registros se escriben en **bloques de 4 KB**; cada bloque abre con magic `0x49474E31`
("IGN1") + número de bloque → si la SD corrompe un bloque, el resto del vuelo se recupera.

Archivos por sesión: `/vuelo_NN.bin` (IMU+baro) y `/vuelo_NN.csv` (1 Hz), NN autoincremental
(escanear al boot). **Nunca sobreescribir.**

---

## 5. Arquitectura de firmware (ESP32, FreeRTOS 2 cores)

```
Core 1 (tiempo crítico)                    Core 0 (todo lo demás)
┌─────────────────────────┐               ┌──────────────────────────┐
│ taskMuestreo (500 Hz)   │  ring buffer  │ taskSD: vacía buffer en  │
│  timer HW → burst I²C   │ ─(32 KB)────> │  bloques de 4 KB         │
│  IMU + baro cada 20ª    │               │ taskTelem: LoRa 1 Hz     │
│  máquina de estados     │               │  + GPS parse + CSV 1 Hz  │
└─────────────────────────┘               └──────────────────────────┘
```

Decisiones clave:

1. **Ring buffer de 32 KB en RAM** entre muestreo y SD. Las escrituras a SD tienen picos de
   latencia de 100–200 ms; 32 KB = ~3 s de datos → los absorbe sin perder muestras.
   Si el buffer se llena, se marca `flags.hueco` en el siguiente registro (dato honesto,
   no silencioso).
2. **El muestreo nunca espera a nadie**: ni a la SD, ni a LoRa, ni al GPS. Timer de hardware
   (`esp_timer` a 2000 µs) despierta la tarea de muestreo con prioridad máxima en core 1.
3. **Log continuo desde el armado.** La detección de eventos anota fases pero NO decide
   cuándo grabar. Si la máquina de estados falla, el vuelo completo queda grabado igual.
4. **`flush` periódico** (cada 4 KB, `f.flush()` cada 2 s): un aterrizaje brusco con archivo
   abierto pierde como máximo los últimos 2 s.
5. SPI compartido SD+LoRa: el acceso queda serializado porque ambos viven en core 0
   (taskSD y taskTelem) con un mutex del bus. El muestreo (core 1) solo usa I²C — sin conflicto.

### Máquina de estados y umbrales iniciales

| Transición | Condición (valores iniciales, se afinan en pruebas) |
|---|---|
| PAD → BOOST | \|a\| > 3 g sostenido 100 ms (50 muestras) |
| BOOST → COAST | \|a\| < 1.5 g sostenido 200 ms tras boost |
| COAST → DESCENSO | vel. vertical baro < −2 m/s sostenido 1 s, **o** choque > 8 g post-coast (eyección) |
| DESCENSO → ATERRIZADO | \|a\| ∈ [0.8, 1.2] g y \|gyro\| < 10 °/s y Δalt < 2 m, todo por 5 s |
| ATERRIZADO | buzzer intermitente (localización) + sigue TX de GPS por LoRa |

Cada transición se escribe al CSV 1 Hz y se transmite por LoRa (campo `estado`).

### Paquete LoRa (1 Hz, compatible con estación terrena actual)

```
IGNIS seq=N st=FASE alt=123.4 vv=-5.2 gmax=8.7 vib=0.35 lat=.. lon=..
```

- `seq=N` — **intacto**: la estación terrena (`RX_GroundStation.ino`) ya parsea `seq=` para
  pérdida de paquetes. Cero cambios en el receptor.
- `gmax` — pico de |a| desde el último paquete (así el choque de eyección llega por telemetría
  aunque la SD muera).
- `vib` — RMS de aceleración de alta frecuencia en la última ventana (resumen de vibración en vivo).

---

## 6. Análisis en tierra (Python: numpy + scipy + matplotlib)

Script `analisis_vuelo.py` (se desarrolla en semana 1, se valida con datos de prueba):

1. **Decodificador** del binario → arrays numpy (validando magic por bloque).
2. **Perfil g**: |a| vs t, anotado con las transiciones de fase; conversión LSB→g (÷2048).
3. **Espectrograma del vuelo completo**: `scipy.signal.spectrogram`, ventana 256, y
   **FFT dedicada del boost** (`scipy.signal.welch` sobre esa ventana) → frecuencias dominantes
   en Hz con su amplitud. Banda válida: hasta 184 Hz (DLPF); declarar posible aliasing arriba.
4. **Choques**: detección de picos post-coast, reporte de amplitud (g) y duración (ms).
5. **Descenso**: altitud baro vs t → tasa de caída media y por tramos; FFT del gyro en banda
   0.1–2 Hz → frecuencia pendular medida vs teórica `√(g/L)/2π`; integral de gz → spin total.
6. **Enlace**: merge del CSV de la estación terrena con la altitud del payload → RSSI y
   pérdida vs altitud (entregable de misión secundaria, la gráfica que ya pedía el informe
   de alineación).

Cada gráfica del script es una lámina directa para la presentación LASC.

---

## 7. Impacto en hardware — **APLICADO 2026-07-28**

Con autorización de rediseño, la limpieza se hizo en el esquemático y PCB de `placa_sensores/`
(no DNP: eliminación real). Validado: **ERC 0 errores**, netlist verificada pin a pin.

- **Eliminados:** MQ-135 (U22), divisor R22/R23, filtro C20, bulk C40, y el boost completo
  MT3608 (U3) + C4 (hoja `sub_boost` borrada). **El riel +5V ya no existe en el diseño.**
- **GPS ahora en +3V3** (el GY-GPS6MV2 trae LDO propio). ⚠️ **Compuerta día 1–2:** probar en
  protoboard que el GPS logra **fix real** alimentado del TPS63020 a 3.3 V — en el bring-up de
  julio solo se verificó NMEA sin antena. Si falla: se re-agrega un boost pequeño solo para GPS.
- **C41 nuevo:** 100 µF (C_1210) en +3V3/GND junto a J50, placa B (era pendiente del split).
- Bus J50: sin cambios físicos; pin 5 (`MQ_AOUT`) quedó spare con no_connect. **Placa A intacta**
  (cobre ruteado no se tocó; GPIO35 simplemente no se lee).
- Placa B gana ~9 cm² y pierde su componente más alto (18 mm) → recolocar y rutear en GUI
  (F8 con "delete extra footprints" OFF por los barrenos H1–H4; trae C41 nuevo).
- Batería: sin heater, el consumo baja a ~150–250 mA promedio → LiPo 1000 mAh da >3 h de pad.

---

## 8. Plan de pruebas (la parte que gana competencias)

Todas se hacen sin cohete, en casa:

| Prueba | Cómo | Valida |
|---|---|---|
| **Estrés SD 30 min** | 500 Hz continuo en mesa, contar huecos (`flags.hueco`) | ring buffer + throughput |
| **Shake test** | taladro/motor con masa excéntrica pegado a la caja, RPM conocidas | que la FFT recupere la frecuencia inyectada (RPM/60 Hz) — calibración del análisis |
| **Drop test** | caída al colchón desde 2–3 m | detección de choque, transición de estados, que la SD no pierda el archivo al impacto |
| **Péndulo** | colgar de cuerda de 1 m y columpiar | frecuencia medida ≈ 0.5 Hz teórica — valida análisis de descenso |
| **Caminata GPS+LoRa** | caminar 200–500 m con estación terrena fija | RSSI vs distancia, pérdida de paquetes, `seq` |
| **Dress rehearsal** | ciclo completo: armar → simular vuelo (agitar, dejar caer, columpiar, reposo) → correr `analisis_vuelo.py` | pipeline entero de punta a punta |

El shake test con frecuencia conocida es el argumento matador ante jueces: demuestra que el
instrumento está **calibrado**, no solo que grabó números.

---

## 9. Cronograma — 2 semanas (28 jul → 11 ago)

| Días | Entregable |
|---|---|
| **1–2** (lun–mar) | Firmware núcleo: timer 500 Hz + burst I²C + ring buffer + SD binaria. Prueba de estrés 30 min **PASS**. |
| **3** (mié) | Máquina de estados + detección de eventos + buzzer post-aterrizaje. |
| **4** (jue) | Telemetría LoRa integrada (`seq`, `st`, `gmax`, `vib`); verificar con `RX_GroundStation` sin tocarlo. |
| **5** (vie) | `analisis_vuelo.py`: decodificador + perfil g + espectrograma con datos del estrés. |
| **6–7** (fin) | Shake test + drop test + péndulo. Afinar umbrales de la máquina de estados con datos reales. |
| **8–9** | Integración en las placas reales (o protoboard completo si los PCB no llegan): GPS + batería + ciclo completo. Decidir GPS a 3V3 vs poblar MT3608. |
| **10** | Dress rehearsal completo + gráficas finales de prueba. |
| **11–14** | Colchón de contingencia + armado de láminas para LASC. |

Riesgo del plan: bajo. El único hardware que aún no se ha probado físicamente es microSD y
LoRa (pendientes de compra desde junio) — **comprarlos el día 1**; ambos se consiguen en
Mercado Libre / AG Electrónica en 2–4 días. Mientras llegan, todo el firmware de muestreo,
buffer y estados se desarrolla y prueba sin ellos (log a Serial).

---

## 10. Reparto sugerido (regla "una placa por persona" → "un bloque por persona")

- **Bloque 1 — adquisición** (timer, I²C burst, ring buffer, SD): la parte de tiempo real.
- **Bloque 2 — estados + telemetría** (detección de eventos, LoRa, buzzer): la parte de lógica,
  se prueba agitando el protoboard — ideal para trabajarla en pareja con datos en vivo.
- **Bloque 3 — análisis Python**: independiente del hardware; puede avanzar desde el día 5
  con datos sintéticos.
