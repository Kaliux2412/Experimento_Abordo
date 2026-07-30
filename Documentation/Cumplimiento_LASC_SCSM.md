---
title: "IGNIS-1 — Auditoría de cumplimiento contra el manual de estándares LASC"
subtitle: "Satellite Challenge Standards Manual, Edición 7 Revisión 2 (efectivo 27 jun 2026)"
author: "Equipo IGNITIA · CanSat IGNIS-1 · Misión de cohete ID 22"
date: "29 de julio de 2026"
---

# IGNIS-1 — Auditoría de cumplimiento contra el manual de estándares LASC

## 1. Alcance y método

Se revisaron las **96 cláusulas** del *Satellite Challenge Standards Manual* (SCSM) Ed. 7 Rev. 2
contra el diseño vigente de IGNIS-1: experimento de caracterización dinámica del vuelo
(`Experimento_Dinamica_Vuelo.md`), hardware de dos placas (`Rediseno_v2_Dinamica.md`), firmware
`Firmware/Vuelo_Dinamica/` y lista de materiales (`BOM_Experimento_Dinamica.md`).

Quedan **fuera de alcance** por no aplicar al proyecto:

- **CUB 5.1.x** (CubeSat) y **PQB 7.1.x** (PocketQube): IGNIS-1 compite en categoría CanSat.
- **SAT 1.3.x** (22 cláusulas de entregables administrativos: Progress Updates, parche de misión,
  video de pitch, Mission Report de máximo 50 páginas, Podium Session). No son requisitos de
  diseño; se listan en la sección 7 para que alguien del equipo los rastree.
- **ORG 2.x**: movido al *LASC General Rules*, documento aparte.

**Verificación:** las cláusulas eléctricas se comprobaron contra los netlists exportados de los
esquemáticos con `kicad-cli`, no contra la documentación (que en tres puntos estaba desfasada de
la realidad). Las de firmware, contra el código fuente compilado.

> **Aviso sobre el resultado más importante de esta auditoría:** el manual dice que el CanSat pesa
> **entre 200 y 400 g**, no "máximo 300 g" como asumían nuestros documentos. Toda decisión que se
> había tomado para ahorrar gramos era innecesaria, y una de ellas —bajar la batería a 500 mAh—
> además violaba la norma de autonomía.

---

## 2. Resumen ejecutivo

| Estado | Cantidad |
|---|---|
| Incumplimientos **corregidos** en esta revisión | 3 |
| Incumplimientos **abiertos** que requieren acción | 6 |
| Puntos de **interpretación** a resolver en el LRR | 2 |
| Datos **por confirmar** con terceros (organización / equipo de cohete) | 4 |
| Cláusulas verificadas como **cumplidas** | 18 |

**Lo que bloquea hoy, en orden:**

1. **La frecuencia de radio.** No se pueden comprar los módulos LoRa hasta que la organización
   asigne la frecuencia. Es la ruta crítica del proyecto y un error de compra inutiliza el par
   completo (vuelo + estación terrena).
2. **La altura de 105 mm.** Las placas miden 100 mm. Depende de la arquitectura de recuperación,
   que se decide con el equipo de cohete.
3. **El kill switch externo.** Requiere que la estructura lo exponga; hoy el switch vive dentro
   del sándwich.

---

## 3. Incumplimientos corregidos en esta revisión

### 3.1. SAT 1.1.2 + GEN 4.1.2 — no se recolectaba humedad **[CORREGIDO]**

> **SAT 1.1.2.** *"The PocketQube or CanSat Mission shall at least collect air temperature,
> humidity and pressure."*
> **GEN 4.1.2.** *"The Satellite Mission shall comply with the minimum mission objectives stated
> on Section 1."*

**Hallazgo.** El firmware configuraba el BME280 con sobremuestreo de humedad (`SAMPLING_X1`) pero
**nunca llamaba `readHumidity()`**. La humedad no se leía, no se registraba en el CSV ni se
transmitía. El objetivo mínimo de misión —el único requisito científico obligatorio del manual—
no se cumplía. El sensor correcto estaba comprado, montado y configurado; simplemente faltaban
las líneas que lo leyeran.

**Gravedad.** Máxima. No es un detalle: es la única cláusula que define qué tiene que medir la
misión, y GEN 4.1.2 la vuelve obligatoria.

**Corrección aplicada.** Se agregó la variable `humRel`, se lee **1 de cada 20 lecturas de
barómetro (~1.25 Hz)** y se registra en la columna nueva `HR_pct` del CSV. La tasa reducida es
deliberada: la humedad cambia lento y su transacción I²C no cabe en todos los ciclos sin apretar
el presupuesto de 2000 µs que ya consumen los dos acelerómetros (720 µs) y el par
presión + temperatura (~600 µs). El manual admite *"stored on-board or transmitted by radio"*,
así que el registro en la microSD es suficiente. Verificado: compila, 29 % de flash.

**Nota favorable.** SAT 1.1.2 dice que el objetivo mínimo *"can be the sole mission or part of a
larger and more complex mission"*. **El experimento de dinámica de vuelo es explícitamente
válido** como misión ampliada, y no existe ninguna cláusula que exija que la misión primaria no se
parezca a la del cohete.

### 3.2. ECS 9.1.6 + 9.1.7 — la lógica del pin RBF estaba invertida **[CORREGIDO]**

> **ECS 9.1.6.** *"The RBF pin shall cut all power to the satellite once it is inserted into the
> satellite."*
> **ECS 9.1.7.** *"The RBF pin shall be removed from the satellite after integration into the
> experimental launch vehicle."*

**Hallazgo.** El conector J2 (RBF) estaba **en serie** en la línea de potencia:
`U40.3 (salida del TP4056) → J2 → SW1 → VSW`. Es decir, el pin tenía que estar **insertado** para
que el CanSat encendiera, y al retirarlo se apagaba. Exactamente al revés de lo que pide la norma,
y en el peor sentido posible: siguiendo el procedimiento del manual —retirar el pin después de
integrar al cohete— el satélite se habría apagado en la rampa.

**Corrección aplicada.** El RBF pasa de cortar corriente a **inhibir el convertidor**:

```
placa B:   J1 → U40 (TP4056) → VBAT_P → SW1 → VSW → bus
           J2 (RBF) ── EN_RBF ── GND
placa A:   VSW ──[R30 100 kΩ]── EN_RBF ── U2.EN (pin 4 del TPS63020)
```

| Condición | Resultado |
|---|---|
| Pin RBF **insertado** | EN a GND, TPS63020 en shutdown, **riel de 3V3 muerto completo** (ESP32, GPS, LoRa, microSD, sensores) |
| Pin RBF **retirado** | EN a VSW por el pull-up, satélite encendido |

No hizo falta ampliar el bus entre placas: la señal `EN_RBF` cruza por **J50 pin 7**, que era el
tercero de tres pines de GND. Con dos GND sobra —170 mA promedio y 300 mA de pico contra los ~3 A
que admite un pin de 2.54 mm—. Costo total del cambio: **una resistencia de 100 kΩ**. Consumo del
pull-up: 37 µA. **SW1 permanece en serie** como interruptor maestro, porque es un requisito
distinto (GEN 4.3.3 y SAF 3.3.6). Verificado: ERC 0 errores en ambas placas, netlist comprobado
pin a pin.

### 3.3. ECS 9.1.3 + GEN 4.3.1 — autonomía menor a 4 horas **[CORREGIDO EN DOCUMENTOS]**

> **ECS 9.1.3.** *"satellite projects shall have at least 4 (four) hours of battery endurance."*
> **GEN 4.3.1.** *"It should be possible for the systems to remain switched on for 4 (four)
> continuous hours."*

**Hallazgo.** El diseño especificaba una batería LiPo de **500 mAh** para ahorrar 10 g. Con un
consumo promedio de 170 mA eso da **2.9 horas**: no cumple.

| Batería | Autonomía a 170 mA | Cumple |
|---|---|---|
| 500 mAh (especificada) | 2.9 h | No |
| **1000 mAh (ya se tiene)** | **5.9 h** | Sí |

**Corrección aplicada.** Se canceló la compra de la batería de 500 mAh y se especifica la de
1000 mAh, que el equipo ya posee. El ahorro de masa que motivaba el cambio era además
contraproducente: con masa mínima de 200 g, sobra masa. Único requisito: ≤6 mm de espesor para
entrar en el núcleo del sándwich.

**Pendiente.** Verificar la autonomía **por medición**, no por cálculo, en la prueba de banco de
30 minutos extrapolada, o mejor en una descarga completa.

---

## 4. Incumplimientos abiertos

### 4.1. CAN 6.1.1 — la altura de 105 mm contra placas de 100 mm

> **CAN 6.1.1 / Tabla 4.** Form factor **1C**: diámetro **66 mm**, altura **105 mm**,
> masa mínima **200 g**, masa máxima **400 g**.

**Hallazgo.** Las dos placas miden **100 mm** de largo y ese lado va sobre el eje del cilindro.
Quedan **5 mm** para tapas, sujeción y —si la recuperación es independiente— paracaídas.

**Atenuante importante.** **REC 10.1.4** dice: *"If a satellite mission opts for an independent
recovery system, the size, mass, and volume of the recovery system shall not be included in the
satellite's form factor calculations and measurements."* Si la recuperación es **independiente**,
el paracaídas **no cuenta** para los 105 mm y el problema se reduce a las tapas y la sujeción.
Si es **dependiente** (el CanSat viaja dentro del cohete y baja con él), tampoco hace falta
paracaídas propio.

**Acción.** Decidir la arquitectura de recuperación con el equipo de cohete (sección 6.2) y, con
esa decisión, medir la envolvente real. Si no alcanza, la salida es acortar las placas: hay
holgura de área (placa A al 64 %, placa B al 44 %).

**Riesgo asociado, distinto y no resuelto:** el manual define **66 mm como el diámetro de la
envolvente externa** del CanSat, no como el diámetro interior del tubo. Todos los cálculos de
altura libre de componentes usan un radio útil de **31.5 mm** (66/2 menos 1.5 mm de pared).
**Si la pared del tubo es más gruesa que 1.5 mm hay que recalcular las alturas**, y varios
componentes van con poco margen: el ESP32 DevKit con zócalo torneado necesita 18.5 mm y a 19 mm
del eje solo hay 19.6 mm disponibles.

### 4.2. CAN 6.1.2 — masa mínima de 200 g

> **CAN 6.1.2.** *"The mass of the CanSat must be between a minimum of 200 g and a maximum of
> 400 g. CanSats that are lighter must take additional ballast with them to reach the 200 g
> minimum mass lower-limit required."*

**Hallazgo.** El presupuesto de electrónica es de **~142 g**. Faltan **≥58 g** para el mínimo, y
sobran 258 g hasta el máximo. No es un incumplimiento del diseño electrónico sino un requisito de
integración que **nuestros documentos no registraban** (decían "límite 300 g").

**Acción.** Pesar el CanSat armado. Si no llega a 200 g, agregar lastre. Consecuencia de
diseño: **quedan sin sentido todas las decisiones tomadas para ahorrar masa** —batería de
500 mAh (ya revertida) y la idea de adelgazar el PCB a 1.0 mm (que además dañaría el experimento,
porque la rigidez de la placa es parte del instrumento).

### 4.3. GEN 4.2.2 — prevención de fuga térmica del LiPo

> **GEN 4.2.2.** *"Materials that can be toxic, flammable or potentially hazardous shall not be
> used. The use of Li-Ion batteries is exempted from this constraint, **provided that there is
> adequate prevention against thermal runaway**."*

**Hallazgo.** La batería va **dentro del núcleo del sándwich**, a 11 mm entre las dos placas.
Con la conversión del diseño a 100 % THT, las puntas de los pines soldados atraviesan las placas
y apuntan al núcleo. Conteo sobre la colocación real de la placa A: **26 puntas de pin caen dentro
del rectángulo de batería** (X 8–50, Y 36–64 mm): 14 del ESP32, 8 del módulo LoRa, 2 del conector
SMA y 2 de R12.

El requisito anterior del diseño era "espuma o Kapton de 1 mm". **Eso no es suficiente**: una
punta de pin limada, bajo vibración de motor de cohete y contra un LiPo, perfora espuma. Una
punción a un LiPo es un incendio, y aquí es también un incumplimiento de norma.

**Acción.** **Separador rígido** de FR4 o policarbonato de 1 mm pegado a las dos caras internas en
la zona de batería, además de: pines cortados al ras (≤1.5 mm) y limados; batería sujeta con
cincho a H5/H6, **nunca comprimida**; inspección visual antes de cada cierre del sándwich.
Ya agregado al BOM y al documento de rediseño.

### 4.4. SAF 3.3.6 — kill switch externo y fácilmente accesible

> **SAF 3.3.6.** *"The satellite shall have an **external and easily accessible** manual hardware
> kill switch that **isolates battery power** from the rest of the satellite payload system."*

**Hallazgo.** SW1 (interruptor deslizable SS12D00) cumple la parte eléctrica: está en serie entre
la salida del TP4056 y el riel VSW, así que **aísla físicamente la batería** del resto del
sistema. Lo que no cumple es el acceso: está montado en la placa B, **dentro del sándwich**.

Nótese que este requisito es **distinto e independiente del RBF**: SAF 3.3.6 pide un interruptor
manual de aislamiento, ECS 9.1.5–9.1.7 piden un pin de inhibición. El diseño corregido tiene los
dos, que es lo correcto.

**Acción.** La estructura debe exponer SW1 con un hueco o un actuador accesible desde fuera del
cilindro, sin violar CAN 6.1.4 (nada puede sobresalir del diámetro). Coordinar con estructura.

### 4.5. STR 8.2.4 — el plomo está prohibido explícitamente

> **STR 8.2.4.** *"Environmentally hazardous materials shall not be used in the satellite project.
> This includes **lead**, mercury, uranium, and any other radioactive materials."*

**Hallazgo.** La soldadura de uso general en el taller es Sn60/Pb40. Una lectura estricta de la
cláusula la excluye, y es un punto verificable en el LRR.

**Acción.** Soldar el artículo de vuelo con **soldadura sin plomo** (Sn99/Ag0.3/Cu0.7 o similar).
Agregado al BOM (~250 MXN). Consideración práctica: la sin plomo funde ~20 °C más alto y humecta
peor, así que conviene practicar en una placa de prueba antes del artículo de vuelo, y **no
mezclar** las dos aleaciones en la misma junta.

### 4.6. CAN 6.1.3 + CAN 6.1.4 + GEN 4.3.4 — ubicación de antenas

> **CAN 6.1.3.** *"Radio antennas and GPS antennas can be mounted externally on the top or bottom
> of the can, depending on the design, **but not on the sides**."*
> **CAN 6.1.4 / GEN 4.3.4.** *"Any antennas, transducers and other elements of the CanSat cannot
> extend beyond the can's diameter until it has left the launch vehicle."*

**Hallazgo.** El conector J30 es un SMA **vertical**: su eje es perpendicular a la placa, o sea
**radial** respecto al cilindro. El cable coaxial sale hacia la pared del tubo. La antena de
433/915 MHz y la del GPS tienen que terminar en la **tapa superior o inferior**, nunca en el
costado, y nada puede sobresalir del diámetro mientras el CanSat esté dentro del cohete.

**Acción.** Definir el ruteo del coaxial desde J30 hasta una tapa, con radio de curvatura
respetado (un coaxial semirrígido doblado en exceso cambia su impedancia y desintoniza el enlace).
La antena del GPS es cerámica y va sobre el módulo: verificar que su vista al cielo no quede
tapada por la tapa metálica, si la tapa es metálica.

---

## 5. Puntos de interpretación para el LRR

### 5.1. ECS 9.1.6 — el alcance de "cut all power"

Con EN en bajo, el TPS63020 queda en shutdown y **todo el riel de 3.3 V muere**. Pero la batería
sigue conectada a la entrada del convertidor y al TP4056, con corriente de reposo de microamperes.

Ésta es la implementación estándar de un inhibit por RBF en la industria y es defendible. **Si el
LRR exige desconexión física**, el plan B ya está identificado: un MOSFET de canal P en serie con
la compuerta manejada por el pin RBF (dos componentes más, sin cambios de conector).

### 5.2. SAF 3.3.7 — puntos expuestos con voltaje vivo

> **SAF 3.3.7.** *"No exposed point or area of the satellite shall carry a live voltage at any
> point during operation of the satellite payload."*

El header del RBF (J2) es, por definición, accesible desde el exterior. Con el pin retirado
—condición de vuelo— su pin 1 queda a ~3.7 V a través del pull-up R30.

**Es una mejora, no un empeoramiento.** En el cableado anterior ese mismo header expuesto llevaba
`VBAT_P`: **la salida directa de la batería, sin límite de corriente**. Tras la corrección lleva
una señal de control limitada a **37 µA** por una resistencia de 100 kΩ, incapaz de causar daño o
arco. Si el LRR objeta la presencia de cualquier tensión en un punto accesible, la mitigación es
recubrir el header con termorretráctil o alojarlo en un rebaje de la estructura.

---

## 6. Datos por confirmar con terceros

### 6.1. Frecuencia de radio — **bloquea compras, es lo más urgente**

> **ECS 9.2.4.** *"All wireless communications should use U.S. or Brazilian legal frequencies."*
> **ECS 9.2.5.** *"Each team shall coordinate frequency allocation with the LASC Organizers."*
> **GEN 4.3.5.** *"It is recommended that teams pay attention to the design of the Satellite
> Project (…) so the radio frequency can be easily modified if necessary."*

Todo el diseño asume **433 MHz**. Esa es la banda ISM de la **Región 1 (Europa)**; en América la
banda ISM estándar es **902–928 MHz**, y el manual exige frecuencia legal en EE.UU. o Brasil
**coordinada con la organización**.

Los módulos de 433 y de 915 MHz **no se comunican entre sí** y hacen falta dos (vuelo y estación
terrena), ambos pendientes de compra desde junio. **Comprar antes de tener la asignación arriesga
inutilizar el par completo.** Del lado del firmware el cambio es de una línea (`LORA_FREQ` es un
`#define`), así que el riesgo es exclusivamente de hardware y de calendario.

**Acción:** pedir la asignación de frecuencia a la organización **antes de pagar los radios**.

### 6.2. Arquitectura de recuperación — dependiente o independiente

> **REC 10.1.3.** Recuperación **dependiente**: el satélite permanece dentro de la bahía de carga
> o del fuselaje **durante toda la operación de lanzamiento**.
> **REC 10.1.4.** Recuperación **independiente**: el tamaño, masa y volumen del sistema de
> recuperación **no se cuentan** en el form factor.

Esta decisión afecta tres cosas a la vez y todavía no está tomada:

1. **La altura de 105 mm** (sección 4.1): con recuperación independiente, el paracaídas no cuenta.
2. **El experimento.** El diseño del experimento asume **eyección del CanSat** y descenso propio:
   hay una fase `EYECCIÓN` con detección de choque, y la transición `COAST → DESCENSO` se dispara
   por ese choque o por el barómetro. **Con recuperación dependiente no hay eyección del CanSat**:
   baja dentro del cohete y esa fase desaparece. El experimento sigue siendo válido —mide el
   ambiente real de la carga útil, que es justamente el objetivo— pero **los entregables de la
   fase de descenso y los umbrales de la máquina de estados se tienen que reescribir**.
3. **REC 10.1.6** exige que el satélite esté protegido contra el daño del evento de despliegue
   iniciado por la electrónica del cohete.

### 6.3. Tasa de descenso esperada

> **REC 10.1.5.** *"The deployment event (…) shall occur at or lower than 1,500 meters above
> ground level, with a target descent rate sufficient to permit data collection but not so high as
> to exacerbate wind drift (e.g., **between 20-45 m/s**)."*

El documento del experimento asume un descenso de **5–7 m/s durante 2–3 minutos**. La guía del
manual sugiere **20–45 m/s**, que desde 1000 m son **22 a 50 segundos**.

Impacto en los entregables: la ventana de análisis del descenso se reduce de ~150 s a ~30 s. A
0.5 Hz de oscilación pendular eso pasa de ~75 ciclos a ~15. **Quince ciclos siguen bastando** para
medir la frecuencia, pero la resolución del espectro empeora y hay que rehacer el cálculo del
entregable antes de prometerlo. Confirmar la tasa real con el equipo de cohete.

### 6.4. Acceso a la batería

> **GEN 4.3.2.** *"The battery shall be easily accessible in case it has to be replaced/recharged."*

La batería está en el núcleo del sándwich, sujeta con cinchos, detrás de seis separadores
metálicos. La **recarga** sí está resuelta sin desarmar nada (cargador TP4056 a bordo con conector
USB), pero el **reemplazo** exige abrir el sándwich completo.

**Acción.** Documentar el procedimiento de reemplazo y medir cuánto tarda; si el LRR lo considera
insuficiente, la alternativa es mover la batería a una bahía accesible desde una tapa, con el costo
de perder la ventaja dinámica de tener la masa dominante sobre el eje y en el centro geométrico
(que es una decisión de diseño del experimento, no un capricho).

---

## 7. Cláusulas verificadas como cumplidas

| Cláusula | Requisito | Cómo se cumple |
|---|---|---|
| GEN 4.1.1 | Presupuesto ≤ USD 1 000 | ~3 580 MXN ≈ **USD 190**. La estación terrena no cuenta para el presupuesto |
| GEN 4.1.3 | Sin desprendimiento deliberado de componentes | Ninguno en el diseño |
| GEN 4.1.5 | Sistema de localización para recuperación | Buzzer activo + GPS + telemetría por LoRa |
| GEN 4.2.1 | Sin explosivos, detonadores ni pirotecnia | Ninguno |
| GEN 4.3.3 | Interruptor maestro accesible | SW1 en serie (acceso físico pendiente, ver 4.4) |
| GEN 4.3.5 | La frecuencia debe poderse modificar | `LORA_FREQ` es un `#define`; el módulo es reemplazable |
| SAT 1.1.1 | Categoría de misión declarada | CanSat, form factor 1C |
| SAT 1.1.2 | Temperatura, humedad y presión | BME280, tras la corrección de la sección 3.1 |
| SAF 3.3.3 | Sin dispositivos energéticos | Ninguno |
| SAF 3.3.4 | Sin sistema de propulsión | Ninguno |
| CAN 6.1.5 | Materiales de estructura recomendados | PLA/PETG o aluminio, según defina estructura |
| STR 8.1.1 | Integridad estructural bajo manejo y lanzamiento | 6 apoyos M2.5, separadores metálicos, primer modo de placa >400 Hz por diseño (**pendiente de verificar con prueba de golpe**) |
| STR 8.2.1 | Materiales ligeros | FR4, polímeros, aluminio |
| ECS 9.1.1 | Sistema de energía propio | TP4056 + TPS63020 + LiPo 1S |
| ECS 9.1.2 | Energía suficiente para la campaña | 5.9 h con la batería de 1000 mAh |
| ECS 9.1.4 | Protección de carga y descarga | TP4056 + batería con PCM |
| ECS 9.1.5 | Pin RBF presente | J2, con la lógica corregida |
| ECS 9.2.1 a 9.2.3 | Comunicación propia, inalámbrica, desde ubicación aislada | LoRa + estación terrena con receptor propio |
| REC 10.1.1 | Sin conexión eléctrica fija al cohete; no comanda despliegues | El CanSat solo registra y transmite; no acciona nada |

**Entregables administrativos a rastrear** (SAT 1.3.x, fuera del alcance técnico): Progress
Updates completos, parche de misión, video de pitch de 2 a 5 minutos con audio y video adecuados,
publicaciones en redes con el parche oficial, **Mission Report en PDF de máximo 50 páginas** según
la guía de estilo de LASC, y material de Podium Session (presentación de 7 a 10 minutos). Conviene
asignar responsable: no son de diseño, pero SAT 1.2.1 condiciona la participación en el evento al
cumplimiento mínimo de todos los hitos.

---

## 8. Plan de acción

| # | Acción | Responsable | Bloquea |
|---|---|---|---|
| 1 | Pedir a la organización la **asignación de frecuencia**; no comprar radios antes | Liderazgo de misión | Compras, pruebas de banco, todo el calendario |
| 2 | Decidir **recuperación dependiente o independiente** con el equipo de cohete | Misión + cohete | Altura de 105 mm, fases del experimento |
| 3 | Confirmar **espesor de pared del tubo** y recalcular alturas si es >1.5 mm | Estructura | Colocación de componentes |
| 4 | Exponer **SW1** al exterior sin sobresalir del diámetro | Estructura | LRR (SAF 3.3.6) |
| 5 | Comprar **soldadura sin plomo** y **lámina rígida** de 1 mm | Compras | Armado del artículo de vuelo |
| 6 | Definir el **ruteo del coaxial** de J30 a una tapa | Estructura + RF | LRR (CAN 6.1.3) |
| 7 | **Pesar** el CanSat armado; preparar lastre si no llega a 200 g | Integración | LRR (CAN 6.1.2) |
| 8 | Verificar la **autonomía de 4 h por medición** | Aviónica | LRR (ECS 9.1.3) |
| 9 | Reescribir los entregables de la **fase de descenso** con la tasa real | Experimento | Mission Report |
| 10 | Documentar el **procedimiento de reemplazo de batería** | Integración | LRR (GEN 4.3.2) |

> **Recordatorio de calendario:** GEN 4.4.2 exige solicitar el LRR **junto con el cohete**, y si el
> satélite no se presenta al mismo tiempo que la misión de cohete, **se deniega el lanzamiento**.
> El LRR se califica por rubro en rojo (denegado), naranja (acción requerida), amarillo
> (provisional), verde (aprobado) o gris (no aplica), con una lista de verificación construida a
> partir de las cláusulas de este manual — es decir, de esta misma auditoría.

---

## 9. Documentos afectados

Las correcciones de la sección 3 ya están aplicadas en:

- `Firmware/Vuelo_Dinamica/Vuelo_Dinamica.ino` — lectura y registro de humedad.
- `KiCad/IGNIS-1/placa_sensores/sub_carga.kicad_sch` y `placa_sensores.kicad_sch` — recableado
  del RBF.
- `KiCad/IGNIS-1/placa_poder_cerebro/sub_energia.kicad_sch` y `placa_poder_cerebro.kicad_sch` —
  pull-up R30 y señal `EN_RBF` en el bus.
- `KiCad/IGNIS-1/docs/Rediseno_v2_Dinamica.md` — pinout del bus, masa 200–400 g, batería de
  1000 mAh, separador rígido, envolvente de 66 mm.
- `Documentation/BOM_Experimento_Dinamica.md` — compras corregidas y aviso de frecuencia.
- `Documentation/Experimento_Dinamica_Vuelo.md` — humedad como entregable de misión mínima.

Verificación de las correcciones: **ERC 0 errores** en ambas placas, netlist comprobado pin a pin
antes y después de cada cambio, y firmware compilando al 29 % de flash y 8 % de RAM.
