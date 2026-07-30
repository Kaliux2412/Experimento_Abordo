---
subtitle: "Propuesta para revisión de los asesores · Sustituye a Propuesta_Experimento_Dinamica.md"
author: "Equipo IGNITIA · CanSat IGNIS-1 · Misión de cohete ID 22 · LASC 2026"
date: "30 de julio de 2026"
---

# IGNIS-1 — El ambiente vibratorio del vuelo dentro de la carga útil

> **Actualizado el 2026-07-30: se retiró el bloque de cosecha piezoeléctrica.** La razón fue
> calendario, no física — la mecánica del voladizo (armado, epóxica con 24 h de curado y sintonía
> iterativa) no cabía antes del cierre del 11 de agosto, y bloqueaba la colocación de la segunda
> placa. El experimento de dinámica, que fue la propuesta original, se sostiene solo. Detalle
> técnico en `Experimento_v3_Dinamica.md`.

## 1. La pregunta

**¿Qué ambiente mecánico experimenta realmente una carga útil dentro de un cohete?** Es decir:
cuánta vibración le llega, en qué frecuencias, y qué golpes recibe en la eyección y en la apertura
del paracaídas.

Es una pregunta que hoy se responde con supuestos. Antes de poner cualquier sensor científico en un
cohete hay que conocer el ambiente que lo va a sacudir, y ese ambiente **no es el del fuselaje**:
es el que sobrevive al montaje de la carga útil. Medir esa diferencia es el aporte.

**El instrumento son dos acelerómetros a 500 muestras por segundo**, montados sobre apoyos rígidos,
que registran cuentas crudas sin procesar.

## 2. Por qué esta propuesta no puede fracasar como la anterior

El experimento previo —detectar condiciones de incendio con un sensor de gas MQ-135— no funcionó, y
la razón fue física, no de implementación. Vale la pena ponerlo lado a lado, porque es el criterio
con el que se debe juzgar cualquier propuesta nueva:

| | MQ-135 (anterior) | Dinámica de vuelo (propuesto) |
|---|---|---|
| Acondicionamiento antes de medir | 24 a 48 horas | **ninguno** |
| Tiempo de respuesta del sensor | 20 a 60 segundos | **microsegundos** |
| ¿Hay algún umbral que cruzar para que exista dato? | Sí, estabilizar el calefactor | **Ninguno** |
| ¿Da dato válido a los 3 segundos de vuelo? | No | **Sí** |
| Duración del vuelo | ~3 minutos | ~3 minutos |

El vuelo corto era el enemigo del experimento anterior. Aquí **el fenómeno rápido es justamente lo
que se quiere capturar**: el acelerómetro responde en microsegundos y no necesita acondicionarse.

**No existe el escenario "no hubo dato".** Un acelerómetro entrega lectura desde el primer
milisegundo en que se enciende, sin umbral que cruzar. Ese fue el criterio que gobernó también el
retiro del bloque piezoeléctrico: se había descartado ya el circuito integrado especializado
(LTC3588) porque necesita acumular carga hasta ~4 V antes de encender y podía no encender nunca en
tres minutos —el modo de falla del MQ-135 con otro disfraz—, y finalmente se retiró el bloque
entero porque su ruta de fabricación no cabía en el calendario.

## 3. Qué se entrega

1. **Perfil de aceleración** del vuelo completo, anotado por fase: despegue, fin de empuje, apogeo,
   eyección, descenso, aterrizaje.
2. **Espectro de vibración del encendido del motor**, con las frecuencias dominantes identificadas:
   la firma estructural del cohete.
3. **Choque de eyección y de apertura del paracaídas**, en magnitud y duración.
4. **Desempeño del paracaídas**: velocidad de caída, frecuencia de oscilación pendular y giro
   acumulado.
5. **Transmisibilidad del montaje de la carga útil**: la razón entre lo que mide la computadora de
   vuelo del cohete en el fuselaje y lo que medimos nosotros dentro. Es el entregable que hoy nadie
   tiene y que le sirve directamente al equipo de cohete para diseñar sujeciones.
6. **Temperatura, humedad y presión del aire** — el objetivo mínimo de misión que exige LASC.
7. **Índice de calidad del enlace de radio** (potencia recibida y pérdida de paquetes contra
   altitud) — la misión secundaria que exige LASC, que se conserva sin cambios.

## 4. Lo que esperamos encontrar, dicho de antemano

Un experimento que no arriesga nada antes de volar no es un experimento. Estas son las afirmaciones
que se pueden **falsar** con los datos del vuelo:

| Afirmación previa | Cómo se falsa |
|---|---|
| La energía de vibración del quemado vive **por encima de 50 Hz** | Si el espectro medido concentra su energía por debajo de 50 Hz, es falsa |
| La computadora del cohete **no puede** ver esa banda a 100 muestras/s | Comparar su espectro con el nuestro en el mismo vuelo |
| La transmisibilidad del montaje **no es 1** | Si la razón entre ambas mediciones da ~1 en toda la banda, el montaje no atenúa y la suposición del equipo era correcta |
| El primer modo propio de nuestra placa está **por encima de 400 Hz** | Prueba de golpe en banco, **antes** de volar. Si sale más bajo, medimos el PCB en vez del cohete y hay que rediseñar el montaje |

> **Nota honesta sobre lo que se perdió con el retiro del piezo.** La versión anterior de esta
> propuesta publicaba una predicción numérica única y contundente (~2 mJ cosechados contra ~40 mJ
> por paquete de radio). Esa era la afirmación más fuerte del documento y **ya no se puede
> sostener**, porque el instrumento que la medía no vuela. Las cuatro afirmaciones de arriba son
> falsables pero menos espectaculares. Es el costo real de la decisión y conviene decirlo antes de
> que lo diga un juez.

## 5. Por qué no duplica la computadora de vuelo del cohete

Es la objeción más razonable que se nos hizo, y ahora la podemos responder con números, no con
opiniones. La computadora del cohete registra a bordo a **100 muestras por segundo**:

| | Computadora del cohete | IGNIS-1 |
|---|---|---|
| Muestreo | 100 /s | **500 /s** |
| Banda de frecuencia válida | hasta 50 Hz | **hasta 184 Hz** |
| Acelerómetros | uno | **dos, separados 34 mm** |
| Dónde mide | en el fuselaje del cohete | **dentro de la carga útil, a través de su montaje** |
| Formato de registro | valores ya convertidos | **cuentas crudas del sensor, sin procesar** |

Las consecuencias concretas:

- **La vibración del motor vive por encima de 50 Hz.** A 100 muestras por segundo, esa banda está
  fuera del alcance de la computadora del cohete: o su filtro la corta, o —si no la corta— se pliega
  hacia frecuencias bajas y produce picos falsos. El espectro del encendido solo lo puede medir un
  instrumento que muestree rápido.
- **El choque de eyección dura menos de 100 milisegundos.** La computadora del cohete lo cubre con
  unas 10 muestras y con el filtro atenuándole el pico; IGNIS-1 con unas 50 sin atenuar.
- **Dos acelerómetros separados** permiten medir la aceleración angular y corregir un error que de
  otro modo contamina todo: un sensor que gira fuera del eje mide una aceleración falsa de hasta
  3 g que parece señal real. Con un solo sensor ese error no se puede detectar.

**Y lo más importante: la duplicación se convierte en colaboración.** La computadora del cohete
mide en el fuselaje; IGNIS-1 mide dentro de la carga útil. **La razón entre ambas mediciones es la
transmisibilidad del montaje de la carga útil** — cuánta vibración pasa de la estructura al
instrumento. Hoy ese número se estima; con las dos mediciones se mide.

Además ya está resuelto el problema técnico que lo hacía difícil: la computadora del cohete registra
el instante exacto en que dispara cada canal pirotécnico, y ese mismo evento aparece como un golpe en
nuestro registro. **Eso da un punto de sincronía entre los dos conjuntos de datos con precisión de
milisegundos.** El resultado conjunto es información de diseño directa para la estructura del cohete,
reutilizable en vuelos posteriores.

## 6. Costo

| Concepto | MXN |
|---|---|
| Compras pendientes | ~2 680 |
| Ya adquirido | ~1 050 |
| **Total del proyecto** | **~3 730** |

**Equivale a unos USD 196, contra el límite de USD 1 000 que fija el reglamento de LASC.** La
estación terrena no cuenta para ese límite.

El retiro del bloque piezoeléctrico ahorra ~170 MXN, que es irrelevante frente al límite. **Lo que
de verdad se ganó fue calendario**, no dinero. Ningún componente del diseño es de montaje
superficial, que es justo el problema de suministro que tuvimos este mes.

## 7. Riesgos y cómo se atienden

| Riesgo | Atención |
|---|---|
| El acelerómetro se satura en el choque de eyección | Se reporta el porcentaje de muestras saturadas y se acota el pico por integración. Si se consigue a tiempo un sensor de alto rango, se añade sin modificar el diseño |
| Falla el acelerómetro y se pierde la misión | Se instalan **dos**, en direcciones distintas del mismo bus: cuestan poco y no requieren conexiones adicionales |
| La placa vibra por sí misma y contamina la medición | Montaje rediseñado con seis apoyos en vez de cuatro, para subir su frecuencia propia por encima de la banda medida. Se verifica con una prueba de golpe **antes** de fabricar |
| Se corrompe la memoria en el aterrizaje | El registro se escribe en bloques identificados: si uno se daña, el resto del vuelo se recupera |
| Falla la memoria en pleno vuelo | La radio transmite en paralelo los valores máximos, así que el dato más importante llega aunque no se grabe |

## 8. Estado actual

| Componente | Estado |
|---|---|
| Diseño del experimento de dinámica | Cerrado y documentado |
| Firmware de vuelo | Escrito; **compilación pendiente de reverificar** tras el retiro del piezo |
| Análisis de datos | **Incompleto**: el script no lee el archivo CSV, donde viven presión, humedad y GPS |
| Esquemáticos de las placas | Verificados sin errores en ambas |
| Colocación de la placa de aviónica | Hecha, pero **su validación geométrica se invalidó** al corregirse el perfil de alturas: el módulo ESP32 no cabe donde está y hay que moverlo ~2 mm |
| Colocación de la segunda placa y trazado | Pendiente (trabajo de escritorio, ahora sin la restricción del piezo) |
| Cumplimiento del reglamento LASC | Auditado contra las 96 cláusulas; **8 incumplimientos, 1 corregido** |
| Compras | Pendientes; **dos de ellas bloqueadas**, ver abajo |
| Pruebas de banco | Pendientes, todas realizables sin cohete |

⚠️ **Restricción mecánica sin resolver:** el form factor permite **105 mm de altura** y las placas
miden 100 mm, lo que deja 5 mm para tapas y estructura. Puede obligar a rediseñar las placas.

El experimento **cumple el objetivo mínimo de misión** que fija el reglamento (temperatura, humedad
y presión del aire, con el sensor BME280). El reglamento permite explícitamente que ese objetivo
mínimo sea *"parte de una misión más grande y compleja"*, que es exactamente lo que es aquí.

## 9. Lo que pedimos

1. **Aprobación de la propuesta** y de la compra de materiales.
2. **Gestión ante la organización de LASC de la asignación de frecuencia de radio**, para el CanSat
   **y** para la computadora de vuelo del cohete. Es lo único que hoy bloquea la ruta crítica: los
   módulos de radio están pendientes desde junio, no se pueden comprar sin saber la frecuencia, y
   comprarlos en la banda equivocada inutiliza el par completo. Además el reglamento exige que la
   asignación se coordine con la organización, y el equipo tiene dos transmisores que van a compartir
   el aire durante el mismo vuelo.
3. **Definición, con el equipo de cohete, de si la recuperación del CanSat será dependiente o
   independiente.** Esa decisión determina si hay eyección —y por lo tanto si existe la fase de
   eyección del experimento— y también resuelve o no la restricción de altura del form factor.

Con esas tres cosas, el experimento se puede cerrar con margen antes de la salida del **26 de
agosto**, que es la fecha real de cierre del hardware, no la de la competencia.

---

## Documentos de referencia

- `Experimento_v3_Dinamica.md` — **documento maestro**: diseño técnico, materiales y plan de pruebas
- `BOM_Sin_Piezo.md` — registro del retiro del piezo y su verificación
- `Cumplimiento_LASC_SCSM.md` — auditoría de las 96 cláusulas del reglamento
- `../KiCad/IGNIS-1/docs/Rediseno_v2_Dinamica.md` — diseño de las placas
- `../Firmware/Vuelo_Dinamica/` — firmware de vuelo y análisis de datos
