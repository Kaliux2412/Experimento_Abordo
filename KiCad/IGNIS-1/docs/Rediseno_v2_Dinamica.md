# IGNIS-1 v2 — Rediseño de placas para el experimento de dinámica de vuelo

**Fecha:** 2026-07-28 · **Sustituye a:** `Split_2_Placas.md` (v1, orientado a incendios/MQ-135)
**Experimento:** `Documentation/Experimento_Dinamica_Vuelo.md`
**Estado:** nada fabricado, nada soldado → rediseño libre.

---

## 1. Por qué se rediseña (no es cosmético)

En v1 el instrumento principal era el MQ-135: un sensor **químico y lento**. Dónde se montara,
qué tan rígida fuera la placa y a qué distancia del eje quedara **daba igual**.

El experimento nuevo mide **aceleración y vibración**. Ahí la mecánica *es* el instrumento:
un acelerómetro mal colocado no da un dato ruidoso, da un **dato falso pero convincente**.
Dos efectos concretos:

### 1.1 Artefacto centrífugo — el error que se ve como señal

Un acelerómetro a distancia `r` del eje de giro mide, además de la aceleración real del centro
de masa, el término `ω²·r`. El CanSat gira bajo paracaídas.

| Giro | Sensor a r = 30 mm | Sensor a r = 8 mm |
|---|---|---|
| 2 rev/s (12.6 rad/s) | 0.48 g falsos | 0.13 g |
| **5 rev/s (31.4 rad/s)** | **3.0 g falsos** | **0.79 g** |
| 8 rev/s (50.3 rad/s) | 7.7 g | 2.0 g |

3 g de artefacto en un descenso que realmente ocurre a 1 g. Sin corregirlo, el reporte es basura.

**Dos consecuencias de diseño:**
1. Los acelerómetros van sobre la **línea central de ancho de la placa** (el eje del tubo), no
   donde quepan.
2. `r` se **documenta con precisión** y se corrige en el análisis usando `ω` del giroscopio.
   Un error conocido y corregido es un resultado; un error desconocido es un fracaso.

### 1.2 Resonancia de la placa — medir el PCB en vez del cohete

Una placa FR4 de 1.6 mm de 58 × 100 mm apoyada **solo en 4 esquinas** tiene su primer modo de
flexión estimado en **100–150 Hz**: justo dentro de la banda de vibración que queremos medir
(hasta 184 Hz por el filtro del MPU). El acelerómetro, montado sobre esa placa, mediría la
resonancia del PCB amplificando lo que venga del cohete.

La frecuencia de un modo de flexión escala como **1/L²**. Partir el claro a la mitad la multiplica
por ~4 → **400–600 Hz**, fuera de la banda. Por eso v2 lleva **6 apoyos en vez de 4**, con dos de
ellos **sobre la línea central**, y los acelerómetros pegados a esos apoyos.

> **Prueba de validación (1 día, sin cohete):** montar la placa con sus separadores, darle un
> golpe seco y correr la FFT **del propio MPU6050**. El pico es el primer modo real. Si sale
> arriba de 400 Hz, el diseño está bien. El instrumento se mide a sí mismo — y esa gráfica es
> una lámina de presentación.

---

## 2. Envolvente mecánica

Sin cambios respecto de v1 (está probada y cabe): dos placas de **58 × 100 mm** en sándwich,
separación **11 mm**, componentes en las caras **externas**.

> ⚠️ **Verificar contra la norma (2026-07-29):** CAN 6.1.1 Tabla 4 define el form factor 1C como
> **Ø 66 mm × 105 mm de alto**, y eso es la **envolvente externa** del CanSat, no el diámetro
> interior del tubo. Los cálculos de altura libre usan un radio útil de **31.5 mm** (66/2 menos
> 1.5 mm de pared). **Si la pared del tubo es más gruesa que 1.5 mm hay que recalcular las
> alturas** con la fórmula de abajo: varios componentes van con poco margen.

`W = 2·√((D/2 − margen)² − (d/2)²) = 2·√(32² − 5.5²) = 63 mm` → 58 mm deja 5 mm de holgura.

### 2.0 Perfil de altura libre — **CORREGIDO 2026-07-30**

> **Las tablas anteriores estaban mal, las dos, y en dirección insegura.**
> `Split_2_Placas.md` §2 (v1) usó radio 33 mm, o sea el tubo **sin descontar la pared**. Este
> documento, al citarla, midió además desde la **cara interna** y **omitió los 1.6 mm de espesor del
> FR4**. Los dos errores se acumulan hasta **3.4 mm** en el borde. Ninguna de las dos tablas debe
> volver a usarse.

Los componentes se montan sobre la **cara externa**, que está a `d/2 + t = 5.5 + 1.6 = ` **7.1 mm**
del eje del tubo. La altura libre en un punto a `x` mm de la línea central de ancho es:

```
h(x) = √(R_util² − x²) − (d/2 + t)     con R_util = 31.5 y d/2 + t = 7.1
```

| x desde la línea central (mm) | 0 | 5 | 10 | 15 | 20 | 25 | 29 |
|---|---|---|---|---|---|---|---|
| **Altura libre real (mm)** | **24.4** | **24.0** | **22.8** | **20.6** | **17.2** | **12.1** | **5.2** |
| ~~v1, no usar~~ | 25.9 | 25.5 | 24.3 | 22.3 | 19.1 | 14.4 | 8.6 |
| Error (optimista por) | 1.5 | 1.5 | 1.5 | 1.7 | 1.9 | 2.3 | 3.4 |

**Altos al centro, bajos al borde. En los últimos 4 mm de cada borde no cabe nada de más de 5 mm.**

| Componente | Alto | Offset máximo admisible |
|---|---|---|
| ESP32 DevKit + zócalo torneado | 18.5 mm | **±18.3 mm** |
| Electrolítico radial D6.3 acostado / de pie | 11 mm | ±26.0 mm |
| GPS / TP4056 / LoRa / microSD | 4–6 mm | ±29 (todo el ancho) |
| ~~Disco piezo Ø20 acostado~~ | — | **Retirado el 2026-07-30**, ver `BOM_Sin_Piezo.md` |

### 2.0.1 ⚠️ El DevKit no cabe donde está — mover 0.65 mm

Con el perfil corregido, la colocación **actual** de `placa_poder_cerebro.kicad_pcb` **no pasa**:

- `U10` está centrado en **x local 22.70**, no en la línea central (29). Con sus 25.4 mm de ancho
  abarca offsets **−19.0 … +6.4 mm**.
- En el borde crítico, a **19.0 mm**, la altura libre real es **18.02 mm**. El DevKit con zócalo
  torneado necesita **18.5 mm** → **falta 0.48 mm**.

**Corrección:** el offset máximo admisible para 18.5 mm de alto es **18.35 mm**, así que basta
**mover `U10` 0.65 mm hacia el centro** (x local 22.70 → **23.35**). Se recomienda mover **2 mm**
(→ 24.70) para dejar margen, si `U30`/`U31` (ambos en x local 47.5) lo permiten sin traslape.

Centrarlo del todo en x = 29 daría 21.7 mm de holgura, pero lo empuja contra `U30`/`U31`.

**Esto invalida la línea "colocación de la placa A validada geométricamente" de los documentos
previos**: la validación se hizo contra el perfil equivocado. Hay que repetirla con la tabla de
arriba. El resto de los componentes de la placa A sí pasa con el perfil corregido.

### 2.1 Apoyos — 6 × M2.5 (cambio principal)

Origen en la esquina inferior izquierda; **+Y apunta a la nariz**.

| # | Posición (mm) | Función |
|---|---|---|
| H1–H4 | (4.5, 4.5) (53.5, 4.5) (4.5, 95.5) (53.5, 95.5) | esquinas |
| **H5** | **(29, 33)** | **centro de ancho — apoyo de U21** |
| **H6** | **(29, 67)** | **centro de ancho — apoyo de U25** |

Idénticos en ambas placas: los mismos 6 espárragos atraviesan las dos y fijan los 11 mm.

- **Separadores metálicos** (latón o aluminio), **no nylon**. El nylon fluye bajo vibración y
  amortigua justo lo que queremos medir.
- Claro máximo sin apoyo: ~34 mm (antes 91 mm).
- Los 6 apoyos también impiden que el conector J50 se separe por vibración.

### 2.2 Batería en el núcleo del sándwich

La batería es la masa individual más grande (~10–20 g). En v1 ocupaba ~1700 mm² de una cara.
En v2 va **dentro del sándwich**, entre H5 y H6.

**Ventajas:** libera 1700 mm² de superficie útil; pone la masa dominante **sobre el eje del tubo
y en el centro geométrico**, que es exactamente lo que quiere un experimento de dinámica
(centro de masa predecible, momentos de inercia simétricos).

**Batería: LiPo 1S 1000 mAh** — la que ya se tiene. ⚠️ **Corregido 2026-07-29:** la recomendación
anterior de bajar a 500 mAh para ahorrar 10 g **viola la norma**. LASC SCSM **ECS 9.1.3** y
**GEN 4.3.1** exigen **mínimo 4 horas de autonomía**, y con 170 mA promedio:

| Batería | Autonomía | ¿Cumple ECS 9.1.3? |
|---|---|---|
| 500 mAh | 2.9 h | ❌ |
| **1000 mAh** | **5.9 h** | ✅ |

Y el ahorro de masa además era contraproducente: el form factor 1C tiene **masa mínima de 200 g**
(sección 7), así que sobra masa, no falta. Requisito de espesor: ≤6 mm para entrar en el núcleo.

**Espacio:** 11 mm de separación − 1.5 mm de pin recortado por cara = **8 mm de aire** para
una batería de 5 mm.

**Zona de batería (coordenadas locales, marcada en `Dwgs.User` de ambas placas):**
**X 8–50, Y 36–64** (42 × 28 mm). Deja libres las franjas de H5 e H6, donde los pines de los
acelerómetros entran al núcleo. Un pack **502540** (25 × 40 × 5 mm) entra con holgura.

> ### ⚠️ Requisito de seguridad — no negociable
> Un pin THT recortado es una punta afilada, y una punción a un LiPo es un incendio.
> En la zona de batería de la cara interna de **ambas** placas:
> 1. Todos los pines THT recortados **al ras (≤1.5 mm)** y limados.
> 2. **Separador RÍGIDO** de FR4 o policarbonato de 1 mm pegado a ambas caras internas en esa
>    zona. ⚠️ **Endurecido 2026-07-29:** con el diseño 100 % THT hay **26 puntas de pin** dentro
>    del rectángulo de batería (14 del ESP32, 8 del LoRa, 2 del SMA, 2 de R12). Espuma o Kapton no
>    detienen una punta limada bajo vibración de cohete. **GEN 4.2.2** permite Li-Ion solo
>    *"provided that there is adequate prevention against thermal runaway"*, así que esto dejó de
>    ser buena práctica y es requisito de norma.
> 3. Batería sujeta con cincho de nylon a H5/H6 — **nunca comprimida** contra los apoyos.
> 4. Inspección visual de la zona antes de cada cierre del sándwich.

---

## 3. Reparto de placas — criterio: EMI

El reparto de v1 lo decidía la energía. En v2 lo decide **el ruido**, porque los dos
instrumentos que quedan sensibles (GPS y LoRa) compiten con el conmutador.

| Placa | Contenido | Área usada |
|---|---|---|
| **A — Aviónica** | ESP32 DevKit, LoRa RFM95 + SMA, microSD, TPS63020 + caps, buzzer, LEDs | ~3690 mm² (**64 %**) |
| **B — Instrumentos** | MPU6050 ×2, BME280, GPS NEO-6M, TP4056 + JST + switch + RBF, C41 | ~2560 mm² (**44 %**) |
| **Núcleo** | batería LiPo | — |

> **Áreas actualizadas 2026-07-29:** todos los pasivos pasaron a THT (ver sección 3.2), que ocupan
> más superficie que los SMD. Placa A subió de 59 % a ~64 %, placa B de 43 % a ~44 %. Sigue
> holgado, y la placa B conserva el espacio libre bajo el GPS para su plano de tierra.

**Por qué así:**

- **El TPS63020 (conmutador, ~2.4 MHz + armónicas) queda en la placa A; el GPS en la B.**
  Los separan 11 mm y **dos planos de tierra**. Ese es el par crítico: el NEO-6M recibe a
  −160 dBm y un buck-boost a 20 mm lo desensibiliza sin que nadie se dé cuenta hasta el vuelo.
- **LoRa se queda junto al ESP32** (SPI corto, sin cruzar el bus — el argumento de v1 sigue
  siendo correcto) y de paso queda lejos del GPS.
- **El TP4056 sí puede ir junto al GPS**: es un cargador **lineal**, y además solo opera con el
  USB conectado en tierra. En vuelo su EMI es exactamente cero.
- **La placa B queda al 43 %**: espacio de sobra para un plano de tierra continuo bajo el GPS y
  para las zonas de keep-out de los acelerómetros. Un instrumento sin espacio es un instrumento
  con ruido.

### 3.1 Colocación obligatoria en la placa B

| Componente | Posición | Motivo |
|---|---|---|
| **U21** MPU6050 #1 (0x68) | **(29, 33)**, pegado a H5 | eje de ancho + apoyo rígido |
| **U25** MPU6050 #2 (0x69) | **(29, 67)**, pegado a H6 | ídem, 34 mm de brazo respecto a U21 |
| Ambos | **misma orientación**, eje X del chip hacia +Y (nariz) | ejes comparables sin matrices de rotación |
| Serigrafía | flecha **"↑ NARIZ"** junto a cada uno | evita el error de integración al revés |
| GPS | mitad opuesta al TPS63020, antena hacia afuera | cielo despejado, lejos del conmutador |

### 3.2 Pasivos THT — reglas de colocación (cambio 2026-07-29)

Los SMD dejaron de conseguirse localmente, así que **el diseño ya no tiene ningún componente
SMD**. El razonamiento eléctrico de por qué esto no degrada nada está en
`Documentation/BOM_Experimento_Dinamica.md` §3; aquí van solo las consecuencias de colocación.

**Se eliminaron C1 (22 µF, VSW) y C10 (100 µF, +3V3)**: eran bulk redundante en el mismo net que
C5 y C2/C32. Quedan 3 electrolíticos de 100 µF en la placa A y 1 en la B.

| Componente | Footprint | Regla de colocación |
|---|---|---|
| C32, C41 | `CP_Radial_D6.3mm_P2.50mm` | **lata de ~11 mm de alto → banda central de la cara externa.** C32 en el extremo lejano, junto a LoRa/microSD; C41 junto a J50. **C2 y C5 pasaron a DNP el 2026-07-30**: el módulo TPS63020 ya trae 100 µF en VIN y 200 µF en VOUT (tres tantalios `107`), así que eran redundantes y no cabían |
| C30, C31 | `C_Disc_D5.0mm_W2.5mm_P5.00mm` | **lo más pegado posible al pin de alimentación** del módulo que desacoplan (C30→LoRa, C31→microSD), **máximo 5 mm**. Es lo único que cubre el flanco rápido. **C11 se eliminó el 2026-07-30**: el DevKit ya trae sus cerámicos junto al WROOM |
| R10, R11, R12 | axial DIN0207 P7.62 horizontal | libre; se acuestan sobre la placa |
| R20, R21 | axial DIN0207, **DNP** | dejar los barrenos y no poblar. **Medido, no supuesto** — ver 3.3 |

> ### ⚠️ Los pines THT salen hacia el LiPo
> La cara componentes es la **externa**, así que las puntas de los pines asoman en la cara
> **interna** — la que ve la batería del núcleo. Regla dura: **ningún pasivo THT dentro del
> rectángulo de batería (X 8–50, Y 36–64)**. Si la colocación obliga a meter uno, aplican íntegras
> las tres reglas de seguridad de la sección 2.2 (corte al ras ≤1.5 mm, limado y Kapton).
>
> Esto también vale para los 6 barrenos y para el header J50: revisar la cara interna con la vista
> 3D antes de mandar a fabricar.
>
> **Conteo real sobre la colocación actual de la placa A (2026-07-30): 26 puntas THT caen dentro
> del rectángulo de batería** — U10 (DevKit) 14, U30 (LoRa) 8, J30 (SMA) 2 y **R12 2**. Los tres
> módulos no caben en otro lado y su mitigación es la barrera rígida que exige GEN 4.2.2, pero
> **R12 es un pasivo y por tanto viola la regla dura de arriba**: está en local (17, 37) y entra
> 1 mm en la zona. Bajarlo a Y < 36 lo saca. Hacerlo al rehacer la colocación.
> La placa B todavía no se puede evaluar: sus footprints siguen fuera del contorno.

### 3.3 Pull-ups del bus I²C — R20/R21 en DNP, **medido el 2026-07-30**

La justificación anterior decía "los GY-521 ya traen 4.7 k". **El valor y el riel estaban mal.**
Medición con multímetro sobre el módulo, sin alimentar:

| Medición | Valor | Qué significa |
|---|---|---|
| SDA → VCC | ~2 MΩ | **abierto** — no hay pull-up contra VCC |
| **SDA → SCL** | **4.5 kΩ** | camino por los **dos** pull-ups en serie → **2.2 kΩ cada uno** |

Las dos lecturas no se contradicen: **los pull-ups van al riel interno de 3.3 V del módulo**, después
de su regulador. El LDO bloquea hacia atrás, así que desde VCC no se ven. Por eso la primera medición
(SDA→VCC) es engañosa y **no sirve como compuerta**; la buena es SDA→SCL.

**Medición del BME280 (mismo método):** SDA→SCL = **19.6 kΩ** → **10 kΩ** por línea.

**Balance del bus completo:**

```
GY-521 x2:  2.2k  ||  2.2k = 1.1 kΩ
+ BME280:   1.1k  ||  9.8k = 989 Ω
```

| | Calculado | Límite I²C | |
|---|---|---|---|
| Corriente de sumidero | 3.3 V / 989 Ω = **3.34 mA** | 3 mA | 🟡 **11 % encima** |
| Tiempo de subida `0.85·R·C` (C ≈ 200 pF) | **168 ns** | 300 ns (fast mode) | ✅ holgado |

**Conclusión: no tocar nada.** El exceso del 11 % es aceptable: los 3 mA son la condición bajo la
cual el fabricante garantiza `V_OL ≤ 0.4 V`, y a 3.34 mA el MPU6050 baja la línea a ~0.1 V reales
contra un umbral de entrada de 0.99 V — casi 10× de margen de ruido. Desoldar los 10 k del BME280
devolvería 3.0 mA exactos, ganancia despreciable a cambio de manipular 0402 en un módulo sin
repuesto.

**R20/R21 se quedan en DNP**, ahora doblemente confirmado: poblarlas llevaría el paralelo a ~700 Ω y
**4.7 mA**, eso sí fuera de especificación. Los barrenos siguen ahí como salida de emergencia.

**El bus tiene que correr a 400 kHz y eso no es negociable:** leer los dos MPU (14 registros cada uno)
a 500 Hz consume ~720 µs del presupuesto de 2000 µs por tick. A 100 kHz serían ~2.7 ms y no cabe. El
firmware lo fija en `Wire.begin(I2C_SDA, I2C_SCL, 400000)`.

> **✅ Compuerta que abrió esta medición y ya quedó cerrada: ¿BME280 o BMP280?**
> El módulo adquirido es el de **4 pines** (VIN, GND, SCL, SDA), con serigrafía `BME/BMP280` y
> `GY-BMEP`: la misma placa para las dos variantes, así que la etiqueta no distingue. CSB y SDO
> vienen cableados de fábrica en modo I²C, y el firmware ya prueba las dos direcciones. El riesgo era
> que **ese formato es el que más se vende etiquetado como BME280 siendo un BMP280**, que **no mide
> humedad** — obligatoria por LASC SAT 1.1.2 — y que además haría fallar
> `Adafruit_BME280::begin()`, llevándose **presión, temperatura y el altímetro completo**.
>
> **Medido 2026-07-30: chip ID `0x60` en la dirección `0x76` → BME280 genuino.** (`0x58` habría sido
> BMP280.) Sketch reutilizable en `Firmware/Test_BME280/`, que además sirve para verificar el bus
> completo antes de soldar: con los dos MPU conectados debe listar `0x68`, `0x69` y `0x76`.

**Al hacer F8 (*Update PCB from Schematic*):** marcar **"Replace footprints with those specified in
the schematic"**, porque los footprints cambiaron de SMD a THT. Con "delete footprints with no
symbol" **OFF** (por los barrenos H1–H6). C1 y C10 hay que borrarlos a mano del PCB, o hacer una
pasada con esa opción ON y volver a agregar los barrenos.

---

## 4. Doble acelerómetro — por qué dos

Cuesta ~$60 MXN, **cero pines nuevos** (I²C resuelve el direccionamiento con AD0) y da tres cosas:

1. **Redundancia del instrumento principal.** El experimento entero cuelga de un chip de $3
   con un solo vuelo disponible. Un MPU muerto en la rampa = misión perdida. Dos, no.
2. **Medición diferencial.** Con `d = 34 mm` de separación sobre el eje, la diferencia entre
   ambos mide directamente la **aceleración angular** y el término centrífugo de cabeceo:
   `(a₂ − a₁)/d = α × d̂ + ω²`. Es decir: **valida el giroscopio con los acelerómetros**,
   dos caminos físicos independientes al mismo número.
3. **Corrección del artefacto de la sección 1.1** con datos medidos, no supuestos.

Configuración: U21 con AD0→GND (**0x68**), U25 con AD0→+3V3 (**0x69**). Mismo bus, mismos
registros, mismo driver. INT independientes (GPIO27 y GPIO35).

### 4.1 Acelerómetro de alto rango — opcional, recomendado si se consigue

El MPU6050 satura a **±16 g** y el disparo de eyección puede pasar de 50 g. Sin un sensor de
alto rango ese pico solo se puede acotar, no medir.

- **Preferido: H3LIS331DL** (±100/200/400 g, **I²C**, 1 kHz, dirección 0x18/0x19).
  Se cuelga del mismo bus: **cero pines adicionales, cero cambios de conector.**
- Alternativa analógica: ADXL377 (±200 g) → necesita 3 canales ADC; quedan libres GPIO36 y
  GPIO39 y habría que sacrificar un INT. Menos limpio.

**Se deja el footprint en la placa B como DNP.** Si llega a tiempo, se puebla y el experimento
reporta el pico de eyección real; si no, se reporta el porcentaje de muestras saturadas y ya.
Cero riesgo para el cronograma.

---

## 5. Bus inter-placa J50 — **el conector no cambia**

Sigue siendo **2×06 de 2.54 mm** (macho en A, hembra en B). El pin 5 llevaba `MQ_AOUT`
(GPIO35 del ESP32, entrada analógica). Como GPIO35 es **input-only** — justo lo que se necesita
para una línea de interrupción — ese pin se **renombra a `MPU2_INT`** y absorbe el segundo
acelerómetro sin agregar un solo contacto.

En la placa A la net `MQ_AOUT` iba **directo de U10.6 (GPIO35) a J50.5**, sin divisor ni filtro
en medio (el divisor R22/R23 vivía en la placa B y ya se eliminó). El renombre es puramente
nominal: **cero rerruteo por este cambio.**

```
1  VSW       2  VSW        <- corriente de todo el sistema: 2 pines
3  GND       4  GND
5  MPU2_INT  6  +3V3
7  EN_RBF    8  SDA        <- era el 3er GND; ahora la inhibicion del RBF
9  SCL      10  MPU1_INT
11 GPS_TX   12  GPS_RX
```

10 nets. El SPI (LoRa + microSD) no cruza el bus: ambos viven en la placa A.

### 5.1 `EN_RBF` — el pin 7 dejó de ser GND (cambio 2026-07-29)

El pin RBF vive en la placa B y el convertidor que tiene que inhibir vive en la placa A, así que
la señal cruza el bus. No hacía falta un contacto nuevo: **el pin 7 era el tercero de tres GND** y
con dos sobra (170 mA promedio, 300 mA de pico, contra ~3 A que aguanta un pin de 2.54 mm).

Por qué se cambió: **LASC SCSM Ed 7 R02, ECS 9.1.6** exige que el pin RBF *corte* la energía
**al insertarse**, y **ECS 9.1.7** que se retire después de integrar al cohete. El cableado v1
tenía J2 **en serie** en la línea de potencia, o sea que el pin tenía que estar *insertado* para
que el CanSat encendiera: exactamente al revés.

```
placa B:  J1 ──> U40 (TP4056) ──VBAT_P──> SW1 ──VSW──> bus
          J2 (RBF) ── EN_RBF ── GND
placa A:  VSW ──[R30 100k]── EN_RBF ── U2.EN (pin 4)
```

- **Pin insertado** → EN a GND → TPS63020 en shutdown → **el riel de 3V3 muere completo**
  (ESP32, GPS, LoRa, microSD, sensores). Consumo por el pull-up: 3.7 V / 100 k = **37 µA**.
- **Pin retirado** → EN a VSW → satélite encendido.
- **SW1 sigue en serie** entre el TP4056 y VSW: es el master switch que pide GEN 4.3.3, un
  requisito distinto del RBF.
- Con las placas separadas (banco), J50.7 queda al aire y el pull-up enciende la placa A sola.

> **Nota para el LRR:** con EN bajo, la batería sigue alimentando la entrada del TPS63020 y el
> TP4056 con corriente de reposo de µA. Es la implementación estándar de un inhibit por RBF y es
> defendible ante "cut all power". Si el LRR exige desconexión física, el plan B es un MOSFET de
> canal P en serie con la compuerta manejada por el RBF (2 componentes más).

---

## 6. Mapa de pines del ESP32

Se conserva el mapa validado en protoboard (BME280, MPU6050 y GPS ya dieron PASS con él).
**Único cambio:** GPIO35 pasa de `MQ_AOUT` a `MPU2_INT`.

| Señal | GPIO | Señal | GPIO |
|---|---|---|---|
| SDA | 33 | SCK | 18 |
| SCL | 32 | MISO | 19 |
| NSS_LoRa | 5 | MOSI | 23 |
| LoRa RST | 14 | CS microSD | 13 |
| DIO0 | 26 | **MPU1_INT** | **27** |
| Buzzer | 25 | **MPU2_INT** | **35** (input-only) |
| GPS_TX → ESP RX2 | 16 | GPS_RX ← ESP TX2 | 17 |
| LED status | 4 | — | — |

**Libres:** GPIO21, 22, 34 (digital/entrada) · GPIO36, 39 (ADC1, reservados para el alto-g analógico).

> GPIO34/35/36/39 no tienen pull-up interno. El INT del MPU6050 es push-pull por defecto,
> así que funcionan sin resistencia externa. **No cambiar el INT a open-drain en el firmware.**

---

## 7. Presupuestos

### Masa — form factor 1C: **mínimo 200 g, máximo 400 g**

> ⚠️ **Corregido 2026-07-29 contra el manual real** (SCSM Ed 7 R02, CAN 6.1.1 Tabla 4 y CAN 6.1.2).
> El documento decía "límite 300 g". Los valores reales son **Ø 66 mm × 105 mm de alto, 200–400 g**,
> y **CAN 6.1.2 obliga a llevar lastre** si el CanSat armado no llega a los 200 g.
>
> **Consecuencia:** el problema no es ahorrar masa, es *alcanzarla*. Con ~131 g de electrónica hay
> que sumar estructura, paracaídas y probablemente **lastre** para cruzar los 200 g. Deja de tener
> sentido cualquier decisión tomada para bajar gramos (batería de 500 mAh, PCB de 1.0 mm).
>
> ⚠️ **La altura de 105 mm es el problema mecánico abierto:** las placas miden **100 mm** de largo,
> así que quedan **5 mm** para tapas, sujeción y paracaídas. Hay que resolverlo con el equipo de
> estructura: o las placas se acortan, o el paracaídas va en un compartimento del cohete.

| Bloque | g |
|---|---|
| ESP32 DevKit | 9 |
| GPS NEO-6M + antena | 15 |
| LoRa + adaptador + SMA/pigtail | 13 |
| microSD + tarjeta | 4 |
| MPU6050 ×2 | 3 |
| BME280 | 1 |
| TPS63020 | 4 |
| TP4056 + JST + switch + RBF | 6 |
| Buzzer | 2 |
| LiPo 1000 mAh | 20 |
| 2 × PCB FR4 1.6 mm 58×100 | 36 |
| 6 separadores M2.5 latón + tornillos | 12 |
| Conectores, pasivos, cable | 10 |
| R30 pull-up del RBF | 0 |
| **Electrónica total** | **~135 g** |

Faltan **≥65 g** para alcanzar el mínimo de 200 g, y sobran 265 g hasta el máximo de 400. La
estructura, el paracaídas y la sujeción los aportan; si no alcanzan, **lastre** (CAN 6.1.2).

> **No adelgazar el PCB a 1.0 mm** para ahorrar 13 g: la rigidez escala con `t³` y aquí la
> rigidez es parte del instrumento (sección 1.2). Y con masa mínima de 200 g, ahorrar gramos es
> justamente lo contrario de lo que conviene.

### Energía

ESP32 ~80 mA · GPS 45 mA · microSD ~25 mA · LoRa ~10 mA (TX 120 mA al 5 % de duty) ·
MPU ×2 8 mA · BME 1 mA → **~170 mA promedio**. Con **1000 mAh: ~5.9 h** ✅ (ECS 9.1.3 pide ≥4 h).
Sin el calefactor del MQ-135 (150 mA) el consumo cayó ~47 %. El pull-up R30 del RBF suma 37 µA.

---

## 8. Integración con el cohete — el requisito que no está en el PCB

El experimento mide la vibración que llega a la carga útil. **Si el CanSat va envuelto en
espuma, se mide la espuma.** Para que el dato represente al cohete, el sándwich debe acoplarse
a la estructura de forma **rígida** (bandeja o rieles atornillados), no por fricción ni relleno
blando. Esto se coordina con el equipo del cohete **antes** de la integración, y se documenta
en el reporte: sin describir el acoplamiento mecánico, el espectro no es interpretable.

---

## 9. Trabajo pendiente

| # | Tarea | Dónde |
|---|---|---|
| 1 | ~~Agregar U25 (MPU6050 0x69) + renombrar `MQ_AOUT`→`MPU2_INT`~~ ✅ hecho | esquemáticos A y B |
| 2 | ~~Regenerar mecánica: 6 barrenos + marcas + limpiar cobre~~ ✅ hecho | ambos PCB |
| 3 | Colocar y rutear desde cero según secciones 2 y 3 | GUI |
| 4 | Comprar: 1× MPU6050, microSD, RFM95W, LiPo 500 mAh, 6 separadores latón M2.5, (H3LIS331DL si hay) | — |
| 5 | ~~**Compuerta:** GPS con fix real alimentado a 3V3~~ ✅ **CERRADA 2026-07-30**: fix 3D sostenido 190 s a 3.3 V, 4–5 satélites usados de 14 vistos, SNR 49 dB-Hz. El riel de +5 V no hace falta. Sketch `Firmware/Test_GPS/` | hecha |
| 6 | **Compuerta:** tap test → primer modo > 400 Hz | placa desnuda montada |
| 7 | Footprint del H3LIS331DL (DNP) | `footprints/IGNIS1.pretty/` |

### Estado de los PCB tras el script (2026-07-28)

Ambos `.kicad_pcb` quedaron **listos para colocar desde cero**:

- **Todo el cobre borrado** (placa A: 496 elementos entre pistas, vías y 5 zonas; placa B: 22).
  No queda ruteo viejo que condicione la colocación nueva.
- **6 barrenos M2.5** en las posiciones de la sección 2.1, **idénticos en ambas placas**.
- **Todos los footprints movidos a un área de staging** a la derecha del contorno (x > 170 mm).
  Se arrastran al contorno al colocar — así ninguna posición vieja se cuela por inercia.
- **Marcas en la capa `Dwgs.User`** (no se fabrican, solo guían): recuadro de la zona de
  batería, `^ NARIZ (+Y)`, y en la placa B las leyendas de U21/U25 junto a H5/H6.

Orden sugerido en la GUI, por placa: F8 (*Update PCB from Schematic*, **"delete footprints with
no symbol" OFF** por los barrenos) → colocar según secciones 2 y 3 → planos de tierra → rutear.

Las tareas 1 y 2 ya se aplicaron por script; 3 en adelante son de banco y GUI.
