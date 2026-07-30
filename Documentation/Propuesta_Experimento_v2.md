---
subtitle: "Propuesta para revisión de los asesores · Sustituye a Propuesta_Experimento_Dinamica.md"
author: "Equipo IGNITIA · CanSat IGNIS-1 · Misión de cohete ID 22 · LASC 2026"
date: "29 de julio de 2026"
---

# IGNIS-1 — El ambiente vibratorio del vuelo y su potencial para alimentar sensores

## 1. La pregunta

Nuestro experimento responde dos preguntas encadenadas:

1. **¿Qué ambiente mecánico experimenta realmente una carga útil dentro de un cohete?**
   Es decir: cuánta vibración le llega, en qué frecuencias, y qué golpes recibe en la eyección y en
   la apertura del paracaídas.
2. **¿Esa vibración alcanza para alimentar un sensor autónomo?**
   Es decir: si se pone un cosechador piezoeléctrico a bordo, ¿cuánta energía produce?

La primera es el instrumento; la segunda es el resultado. **Y la clave de la propuesta es que son un
solo experimento, no dos:** la vibración medida es la variable de entrada, la energía cosechada es
la variable de salida, y entre las dos hay un modelo físico que se puede validar. Medimos el
espectro, predecimos con el modelo cuánta energía debería producir el cosechador, medimos cuánta
produjo de verdad, y comparamos.

**Validar un modelo es un resultado positivo aunque el número salga pequeño.** Eso es lo que
distingue este experimento de una recolección de datos a ver qué sale.

## 2. Por qué esta propuesta no puede fracasar como la anterior

El experimento previo —detectar condiciones de incendio con un sensor de gas MQ-135— no funcionó, y
la razón fue física, no de implementación. Vale la pena ponerlo lado a lado, porque es el criterio
con el que se debe juzgar cualquier propuesta nueva:

| | MQ-135 (anterior) | Dinámica + piezo (propuesto) |
|---|---|---|
| Acondicionamiento antes de medir | 24 a 48 horas | **ninguno** |
| Tiempo de respuesta del sensor | 20 a 60 segundos | **microsegundos** |
| ¿Hay algún umbral que cruzar para que exista dato? | Sí, estabilizar el calefactor | **Ninguno** |
| ¿Da dato válido a los 3 segundos de vuelo? | No | **Sí** |
| Duración del vuelo | ~3 minutos | ~3 minutos |

El vuelo corto era el enemigo del experimento anterior. Aquí **el fenómeno rápido es justamente lo
que se quiere capturar**: la medición es mecánica y eléctrica, y ambas responden en microsegundos.

Un detalle deliberado del diseño del cosechador: **se descartó usar el circuito integrado
especializado** (LTC3588) porque necesita acumular carga hasta ~4 V antes de encender, y con
corrientes de microamperes podía no encender nunca en un vuelo de 3 minutos. Habría sido el mismo
modo de falla que el MQ-135 con otro disfraz. En su lugar se mide de forma pasiva: el piezo carga un
capacitor conocido y se registra su voltaje. **Si hay energía se lee; si hay poca, también se lee.**
No existe el escenario "no hubo dato".

## 3. Qué se entrega

1. **Perfil de aceleración** del vuelo completo, anotado por fase: despegue, fin de empuje, apogeo,
   eyección, descenso, aterrizaje.
2. **Espectro de vibración del encendido del motor**, con las frecuencias dominantes identificadas:
   la firma estructural del cohete.
3. **Choque de eyección y de apertura del paracaídas**, en magnitud y duración.
4. **Desempeño del paracaídas**: velocidad de caída, frecuencia de oscilación pendular y giro
   acumulado.
5. **Energía vibratoria cosechada**, medida en dos frecuencias distintas para obtener su
   distribución espectral, no solo el total.
6. **Validación del modelo de cosecha**: energía predicha a partir del espectro medido contra
   energía realmente medida.
7. **Regla de diseño reutilizable**: cuántos centímetros cuadrados de piezoeléctrico, o cuántos
   segundos de quemado, haría falta para alimentar un sensor de consumo dado.
8. **Índice de calidad del enlace de radio** (potencia recibida y pérdida de paquetes contra
   altitud) — la misión secundaria que exige LASC, que se conserva sin cambios.

## 4. Lo que esperamos encontrar, dicho de antemano

Publicamos la predicción **antes** del vuelo, porque un experimento que no arriesga un número no es
un experimento:

| Cantidad | Estimación previa |
|---|---|
| Energía cosechada en todo el vuelo | **~2 milijoules** |
| Energía que cuesta transmitir un solo paquete de radio | **~40 milijoules** |
| Veredicto esperado | **Falta un factor de 20** |

Es decir: **esperamos demostrar que la cosecha piezoeléctrica no es viable para una misión de tres
minutos**, y entregar el número exacto que lo sustenta en lugar de la impresión general.

Un resultado negativo cuantificado es un resultado. La estimación se apoya en un espectro de
vibración **supuesto**, y medir ese espectro real es precisamente la mitad del experimento: si la
vibración resulta mayor de lo previsto, la conclusión cambia y ese es el hallazgo. En cualquiera de
los dos casos, el equipo termina con un dato que hoy nadie tiene.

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
| Bloque piezoeléctrico completo (2 canales) | ~150 |
| Resto del proyecto (ya presupuestado) | ~3 580 |
| **Total del proyecto** | **~3 730** |

**Equivale a unos USD 195, contra el límite de USD 1 000 que fija el reglamento de LASC.** La
estación terrena no cuenta para ese límite.

El bloque piezoeléctrico añade **$150 MXN y unos 4 cm² de placa**. Todos sus componentes se
consiguen localmente y ninguno es de montaje superficial, que es justo el problema de suministro que
tuvimos este mes.

## 7. Riesgos y cómo se atienden

| Riesgo | Atención |
|---|---|
| El acelerómetro se satura en el choque de eyección | Se reporta el porcentaje de muestras saturadas y se acota el pico por integración. Si se consigue a tiempo un sensor de alto rango, se añade sin modificar el diseño |
| Falla el acelerómetro y se pierde la misión | Se instalan **dos**, en direcciones distintas del mismo bus: cuestan poco y no requieren conexiones adicionales |
| La placa vibra por sí misma y contamina la medición | Montaje rediseñado con seis apoyos en vez de cuatro, para subir su frecuencia propia por encima de la banda medida. Se verifica con una prueba de golpe **antes** de fabricar |
| El elemento piezoeléctrico se rompe en la eyección | La cerámica es frágil: lleva **topes mecánicos** que limitan su recorrido a 1 mm. En operación normal se mueve 0.22 mm |
| El cosechador no produce nada medible | Es un resultado válido y cuantificado, no una falla. Se reporta la cota superior de energía disponible |
| Se corrompe la memoria en el aterrizaje | El registro se escribe en bloques identificados: si uno se daña, el resto del vuelo se recupera |
| Falla la memoria en pleno vuelo | La radio transmite en paralelo los valores máximos, así que el dato más importante llega aunque no se grabe |

## 8. Estado actual

| Componente | Estado |
|---|---|
| Diseño del experimento de dinámica | Cerrado y documentado |
| Firmware de vuelo | Escrito, compilando, con diagnóstico integrado |
| Análisis de datos | Escrito y validado con un vuelo simulado |
| Esquemáticos de las placas | Verificados sin errores |
| Colocación de la placa de aviónica | Terminada y validada geométricamente |
| Bloque piezoeléctrico | Diseñado; falta integrarlo al esquemático |
| Colocación de la segunda placa y trazado | Pendiente (trabajo de escritorio) |
| Cumplimiento del reglamento LASC | Auditado contra las 96 cláusulas; ver documento aparte |
| Compras | Pendientes; **una de ellas bloqueada**, ver abajo |
| Pruebas de banco | Pendientes, todas realizables sin cohete |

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

- `Experimento_Dinamica_Vuelo.md` — diseño técnico detallado y plan de pruebas
- `Cumplimiento_LASC_SCSM.md` — auditoría de las 96 cláusulas del reglamento
- `BOM_Experimento_Dinamica.md` — lista de materiales y presupuesto
- `../KiCad/IGNIS-1/docs/Rediseno_v2_Dinamica.md` — diseño de las placas
- `../Firmware/Vuelo_Dinamica/` — firmware de vuelo y análisis de datos
