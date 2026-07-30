---
subtitle: "Definición del experimento, diseño del bloque piezoeléctrico y lista completa de materiales"
author: "Equipo IGNITIA · CanSat IGNIS-1 · Misión de cohete ID 22 · LASC 2026"
date: "29 de julio de 2026"
---

# IGNIS-1 v2 — Ambiente vibratorio del vuelo y cosecha de energía

## 1. Qué mide el experimento

Dos preguntas encadenadas, que forman **un solo experimento**:

1. **¿Qué ambiente mecánico recibe realmente una carga útil dentro de un cohete?**
   Vibración del motor y su espectro, perfil de aceleración, choque de eyección, apertura de
   paracaídas, oscilación y giro en descenso.
2. **¿Esa vibración alcanza para alimentar un sensor autónomo?**
   Cuánta energía produce un cosechador piezoeléctrico expuesto a ese ambiente.

El encadenamiento es lo que da valor científico: **el espectro medido es la variable
independiente, la energía cosechada la dependiente, y entre las dos hay un modelo físico que se
valida.** Medimos el espectro, predecimos con el modelo, medimos la energía real, comparamos.
Validar un modelo es un resultado positivo aunque el número salga pequeño.

**Predicción publicada de antemano:** ~2 mJ cosechados en todo el vuelo, contra ~40 mJ que cuesta
transmitir un solo paquete de radio. Es decir, esperamos demostrar que **falta un factor de 20** y
entregar el número que lo sustenta. La estimación se apoya en un espectro supuesto; medir el real
es la mitad del experimento.

## 2. El bloque piezoeléctrico

### 2.1 Circuito, por canal

```
piezo ── puente Schottky 4× 1N5819 ── C_med 220 µF ── divisor 1M/1M ── ADC
                                           │              │
                                          GND           100 nF
                                                          │
                                                         GND
```

Energía cosechada: **E = ½·C·V²**, con `V(t)` registrado a 20 Hz → se obtiene `dE/dt` por fase de
vuelo. Con 2 mJ en 220 µF el capacitor llega a **4.0 V**, perfectamente legible.

### 2.2 Las cuatro decisiones de diseño y su porqué

**Sin LTC3588.** El circuito integrado especializado necesita acumular carga hasta ~4 V antes de
habilitar su salida, y con corrientes de microamperes podía **no encender nunca** en un vuelo de
3 minutos: el mismo modo de falla del MQ-135 con otro disfraz. La rectificación pasiva **no tiene
umbral de arranque**: si hay 2 mJ se lee, si hay 0.02 mJ también. No existe el escenario "no hubo
dato". Además el LTC3588 es SMD y de importación, dos problemas más.

**Dos canales, no uno.** Con masas punta distintas (f₀ ≈ 80 Hz y ≈ 200 Hz) se mide la
**distribución espectral** de la energía cosechable, no solo el total. Cuesta un piezo y un
capacitor más.

**Diodos Schottky, no silicio común.** Cada semiciclo atraviesa dos diodos: con 1N5819 son ~0.6 V
de pérdida contra ~1.4 V de un 1N4148. En una señal de pocos voltios eso es la diferencia entre
medir y no medir.

**100 nF a la salida del divisor.** El nodo sale con **500 kΩ de impedancia** y viaja por un arnés
junto al riel de potencia: sin ese capacitor se le acopla ruido. De paso resuelve la impedancia de
fuente que pide el ADC del ESP32, porque el convertidor toma su carga del capacitor y no del
divisor.

> **Limitación conocida y corregible:** el divisor drena el capacitor de medición con
> `τ = 2 MΩ × 220 µF = 484 s`. Sobre 180 s de vuelo se fuga ~30 %. Se corrige analíticamente porque
> R y C se conocen (`dV/dt_fuga = V/RC`), y el error va en **dirección conservadora**: subestima la
> energía. La alternativa era un amplificador operacional como búfer; no vale el componente.

### 2.3 Mecánica

Viga en voladizo de shim de latón de 25 × 6 mm sujeta a un espárrago, con el disco piezo de 27 mm
pegado y una tuerca como masa punta. **Topes a ±1 mm.**

Amplitud a resonancia: `X = a/ω² = 87/628² = 0.22 mm`. Los topes no son para la operación normal
—sobra espacio— sino para que el choque de eyección no rompa la cerámica, que es frágil.

## 3. Mapa de pines y bus

### 3.1 ESP32

| Señal | GPIO | Señal | GPIO |
|---|---|---|---|
| SDA | 33 | SCK | 18 |
| SCL | 32 | MISO | 19 |
| NSS LoRa | 5 | MOSI | 23 |
| LoRa RST | 14 | CS microSD | 13 |
| DIO0 | 26 | MPU1_INT | 27 |
| Buzzer | 25 | **Piezo canal 1** | **35** (ADC1_CH7) |
| GPS_TX → RX2 | 16 | **Piezo canal 2** | **36** (ADC1_CH0) |
| LED status | 4 | — | — |

GPIO35 y GPIO36 son *input-only* y sin pull-up interno: entradas analógicas limpias. GPIO35 heredó
la pista que dejó `MPU2_INT` al salir del bus. **Libres:** GPIO21, 22, 34, 39.

### 3.2 Arnés de 12 conductores

El conector macho/hembra board-to-board **se reemplaza por un arnés cableado**, por tres razones:
no se consiguió el conector; obliga a que una placa sea espejo de la otra; y su altura acoplada
(8.5 + 2.54 = 11.04 mm) tiene que coincidir con los separadores de 11 mm, o sea **0.04 mm de
margen** — bajo vibración eso es contacto intermitente por fretting, que falla en vuelo y no en
banco.

**No hace falta cambiar el diseño:** el footprint 2×06 ya es un campo de 12 barrenos THT y se le
suelda alambre directo. Si aparece el conector, se puebla sin rediseñar.

```
 1  VSW        2  PZ2_V
 3  GND        4  GND
 5  PZ1_V      6  +3V3
 7  EN_RBF     8  SDA
 9  SCL       10  MPU1_INT
11  GPS_TX    12  GPS_RX
```

**12 nets exactos, sin duplicados salvo GND.** Se quitó `MPU2_INT` (era solo diagnóstico de salud;
el muestreo lo gobierna el temporizador) y se quitaron los pines repetidos de VSW, porque el arnés
lleva un conductor por net. El INT del segundo acelerómetro quedó con marca de *no conectado*.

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

## 4. Entregables

1. Perfil de aceleración del vuelo completo, anotado por fase.
2. Espectro de vibración del encendido, con frecuencias dominantes: la firma estructural del cohete.
3. Choque de eyección y de apertura de paracaídas, en magnitud y duración.
4. Desempeño del paracaídas: tasa de caída, frecuencia pendular, giro acumulado.
5. **Energía cosechada, en dos frecuencias**, con su distribución espectral.
6. **Validación del modelo de cosecha:** energía predicha desde el espectro medido contra medida.
7. **Regla de diseño reutilizable:** cuánta área de piezo o cuántos segundos de quemado harían
   falta para alimentar un sensor de consumo dado.
8. Temperatura, humedad y presión del aire — objetivo mínimo de misión (LASC SAT 1.1.2).
9. Calidad del enlace de radio contra altitud — misión secundaria obligatoria.

---

# 5. Lista completa de materiales

Extraída de los esquemáticos con `kicad-cli sch export bom`, no escrita a mano.
**El diseño no tiene ni un componente SMD.**

## 5.1 Placa A — Aviónica (21 componentes)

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
| **R30** | **100 kΩ — pull-up de EN, lógica del RBF** | 1 | axial 1/4 W | **No** |

## 5.2 Placa B — Instrumentos y cosecha (28 componentes)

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
| **J3, J4** | **Discos piezo de 27 mm (por 2 hilos)** | 2 | header 1×02 | **No** |
| **D10–D17** | **1N5819 Schottky — dos puentes de 4** | 8 | DO-41 | **No** |
| **C50, C51** | **220 µF / 16 V — capacitores de medición** | 2 | radial D8 P3.5 | **No** |
| **C52, C53** | **100 nF — filtro de salida del divisor** | 2 | disco P5.08 | **No** |
| **R50–R53** | **1 MΩ — dos divisores 1M/1M** | 4 | axial 1/4 W | **No** |
| ~~R20, R21~~ | Pull-ups I²C 4.7 kΩ — **DNP** | 0 | axial, sin poblar | — |

> **R20 y R21 quedan sin poblar** pero con sus barrenos: los módulos GY-521 traen sus propios
> pull-ups de 4.7 kΩ. **Comprobación de 10 segundos antes de fabricar:** medir con el multímetro la
> resistencia entre SDA y VCC del módulo. Si es ~4.7 kΩ, quedan DNP; si sale abierto, se pueblan.

## 5.3 Mecánica y armado

| Componente | Cant | Costo aprox. | Notas |
|---|---|---|---|
| PCB 58 × 100 mm, 2 capas, FR4 **1.6 mm** | 2 | 600 | **No pedir 1.0 mm**: la rigidez escala con t³ y aquí es parte del instrumento |
| Separadores M2.5 × 11 mm **metálicos** | 6 | 90 | Latón o aluminio. **No nylon**: fluye bajo vibración y amortigua justo lo que se mide |
| Tornillos y tuercas M2.5 | 12 | 60 | Los de H5 y H6 con **cabeza baja ≤2 mm**: quedan debajo del DevKit |
| Tira hembra torneada 1×20 (zócalo del ESP32) | 2 | 120 | **Obligatoria, no preferida**: la de pin estampado levanta 8.5 mm y no cabe en el tubo |
| **Lámina rígida de FR4 o policarbonato 1 mm** | 1 | 80 | Seguridad de la batería, exigido por GEN 4.2.2 |
| **Soldadura sin plomo** (Sn99/Ag0.3/Cu0.7) | 1 | 250 | **STR 8.2.4 prohíbe el plomo** |
| Shim de latón, tuercas y topes (voladizos piezo) | — | 60 | 25 × 6 mm por canal |
| Alambre trenzado 26–28 AWG para el arnés | — | 20 | 12 conductores × ~40 mm |
| Cincho de nylon y termofusible | — | 30 | Alivio de esfuerzo y sujeción de la batería |
| LiPo 1S **1000 mAh**, ≤6 mm de espesor | 1 | — | **Ya se tiene.** Da 5.9 h; la de 500 mAh daba 2.9 y no cumple ECS 9.1.3 |

## 5.4 Estación terrena (no vuela, no cuenta para el presupuesto de LASC)

| Componente | Cant | ¿Se tiene? | Costo aprox. |
|---|---|---|---|
| ESP32 DevKit (segunda unidad) | 1 | No | 180 |
| LoRa RFM95W (misma banda que el de vuelo) | 1 | No | 250 |
| Antena con conector SMA | 1 | No | 150 |
| Laptop y cable USB | 1 | Sí | — |
| Antena Yagi direccional (opcional) | 1 | No | 600 |

## 5.5 Compras pendientes

| Prioridad | Concepto | MXN |
|---|---|---|
| ALTA | Módulo microSD + tarjeta clase 10 | 150 |
| **BLOQUEADA** | **LoRa RFM95W ×2 (vuelo + tierra) — ver aviso** | 500 |
| **BLOQUEADA** | **Conector SMA + antena — ver aviso** | 150 |
| ALTA | Lámina rígida 1 mm + soldadura sin plomo | 330 |
| MEDIA | MPU6050 GY-521 (segunda unidad) | 70 |
| MEDIA | Separadores metálicos M2.5 ×6 + tornillería | 150 |
| MEDIA | Tira hembra torneada ×2 | 120 |
| MEDIA | **Bloque piezo completo:** 2 discos, 8× 1N5819, 2× 220 µF, 4× 1 MΩ, 2× 100 nF, 2 headers, shim y topes | 170 |
| BAJA | R30 100 kΩ y pasivos sueltos | 30 |
| ALTA | Fabricación de los 2 PCB | 600 |
| — | Estación terrena | 580 |
| | **Total pendiente** | **~2 850** |

**Presupuesto total del proyecto: ~3 900 MXN ≈ USD 205**, contra el límite de **USD 1 000** que
fija GEN 4.1.1. La estación terrena no cuenta para ese límite.

> ## ANTES DE COMPRAR LOS RADIOS
> **ECS 9.2.4 y 9.2.5** exigen que la frecuencia sea legal en Estados Unidos o Brasil y que **la
> asignación se coordine con los organizadores de LASC**. El diseño asume 433 MHz, que es la banda
> ISM de la Región 1 (Europa); en América la banda estándar es 902–928 MHz.
>
> Hay que pedir **dos asignaciones**, no una: la computadora de vuelo del cohete transmite paquetes
> de 98 bytes cada 600 ms a SF9/BW125, lo que da **533 ms de tiempo en el aire, o sea 89 % de
> ocupación del canal**. Si el CanSat va en la misma frecuencia, las colisiones son seguras.
>
> Los módulos de 433 y de 915 MHz no se comunican entre sí y hacen falta cuatro en total. `LORA_FREQ`
> en el firmware es un `#define`: del lado del software el cambio es de una línea.

---

## 6. Estado del firmware

Compila en **30 % de flash y 8 % de RAM**. Lo nuevo de esta versión:

- Lectura de los **dos canales piezo a 20 Hz** en la tarea de servicio, nunca en la de muestreo: una
  lectura de ADC toma decenas de microsegundos y el presupuesto de 2000 µs del ciclo ya lo ocupan
  los dos acelerómetros y el barómetro. Se usa `analogReadMilliVolts`, que aplica la calibración de
  fábrica del chip en vez de escalar a mano.
- Columnas nuevas en el CSV: `pz1_V`, `pz2_V` (voltaje del capacitor, ya corregido por el divisor) y
  `HR_pct` (humedad). La cabecera del archivo guarda `C_med`, el factor del divisor y `τ` de fuga,
  así que el análisis en tierra es autocontenido.
- El diagnóstico por puerto serie muestra energía en milijoules en vivo, útil en el shake test.
- Corrección de un defecto que **corrompía el registro completo**: el buffer entre tareas aceptaba
  escrituras parciales y podía partir un registro de 32 B, corriendo todo el binario a partir de ahí.

**Pendiente de firmware:** agregar al script de análisis el cálculo de energía con corrección de
fuga, y el ajuste del modelo de cosecha contra el espectro medido.

## 7. Plan de pruebas — todo sin cohete

| Prueba | Cómo | Qué valida |
|---|---|---|
| Estrés de memoria 30 min | 500 Hz continuo en mesa, contar huecos | Buffer y throughput |
| **Shake test** | Motor con masa excéntrica a RPM conocidas | Que la FFT recupere la frecuencia inyectada **y** que el piezo cargue el capacitor. Es la prueba que demuestra que el instrumento está calibrado |
| **Barrido de frecuencia** | Variar las RPM del agitador | Recuperar la curva de respuesta de los dos voladizos y confirmar sus f₀ |
| Drop test | Caída a un colchón desde 2–3 m | Detección de choque, transición de estados, integridad del archivo, **supervivencia de la cerámica piezo** |
| Péndulo | Colgar de una cuerda de 1 m | Frecuencia medida contra teórica |
| Prueba de golpe | Golpe seco a la placa montada + FFT del propio MPU | Primer modo de la placa > 400 Hz. **Compuerta antes de fabricar** |
| Caminata GPS + LoRa | 200–500 m con la estación fija | RSSI, pérdida de paquetes, secuencia |
| Ensayo completo | Ciclo entero y correr el análisis | Cadena de punta a punta |

## 8. Trabajo pendiente de hardware

| # | Tarea | Dónde |
|---|---|---|
| 1 | F8 con *"Replace footprints"* encendido; voltear C30 y C31 al frente | GUI, placa A |
| 2 | Colocar la placa B con el bloque piezo incluido | GUI |
| 3 | Planos de tierra y ruteo de ambas placas | GUI |
| 4 | Fabricar los voladizos piezo y medir sus f₀ reales | Banco |
| 5 | **Compuerta:** GPS con fix real alimentado a 3.3 V | Protoboard |
| 6 | **Compuerta:** primer modo de la placa > 400 Hz | Placa desnuda montada |
| 7 | Medir pull-ups del GY-521 y corriente del buzzer | Multímetro |

Verificación al día de hoy: **ERC 0 errores en ambas placas**, netlist comprobado pin a pin en cada
cambio, colocación de la placa A validada geométricamente (contorno, traslapes, barrenos, altura
libre dentro del tubo y pines sobre la batería) y firmware compilando.

---

## Documentos de referencia

- `Propuesta_Experimento_v2.md` — propuesta breve para los asesores
- `Cumplimiento_LASC_SCSM.md` — auditoría de las 96 cláusulas del reglamento
- `Experimento_Dinamica_Vuelo.md` — diseño técnico del bloque de dinámica
- `../KiCad/IGNIS-1/docs/Rediseno_v2_Dinamica.md` — diseño mecánico y de placas
- `../Firmware/Vuelo_Dinamica/` — firmware de vuelo y análisis
