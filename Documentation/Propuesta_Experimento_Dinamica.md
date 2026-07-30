# Propuesta de experimento a bordo — IGNIS-1: caja negra del vuelo

> ## SUSTITUIDO
> Esta propuesta quedó reemplazada el 29 de julio de 2026 por **`Propuesta_Experimento_v2.md`**,
> que agrega el bloque de cosecha piezoeléctrica, la respuesta con números a la objeción de
> duplicación con la computadora de vuelo del cohete, y las correcciones derivadas de auditar el
> reglamento de LASC (masa de 200 a 400 g, batería de 1000 mAh, frecuencia de radio pendiente de
> asignación). **No presentar este documento.**


**Equipo IGNITIA** · CanSat IGNIS-1 · Misión de cohete ID 22 · LASC 2026 (2–5 de septiembre)
**Fecha:** 29 de julio de 2026 · **Documento:** propuesta para revisión de dirección

---

## 1. Resumen

Proponemos convertir a IGNIS-1 en la **caja negra instrumentada del vuelo**: un registrador que
mide, a 500 muestras por segundo, todo el ambiente mecánico que experimenta una carga útil desde
la rampa hasta el aterrizaje —vibración del motor, perfil de aceleración, choque de eyección,
apertura del paracaídas y dinámica del descenso.

La idea de fondo es simple: **antes de poner un instrumento científico en un cohete hay que
conocer el ambiente que lo va a sacudir.** Ese ambiente casi nunca se mide, y sin medirlo el
diseño de cualquier carga útil futura se hace a ciegas.

El experimento **no requiere comprar sensores nuevos**: usa el acelerómetro, el giroscopio y el
barómetro que el CanSat ya tiene. Todo el desarrollo es firmware y análisis de datos, que ya
están escritos y probados.

## 2. Qué se mide

El vuelo se divide en fases y en cada una hay una pregunta concreta que responder:

| Fase | Pregunta |
|---|---|
| Encendido y ascenso | ¿Qué espectro de vibración transmite el motor a la carga útil? |
| Ascenso balístico | ¿Cuál es el perfil real de aceleración: despegue, fin de empuje, apogeo? |
| Eyección | ¿De qué magnitud y duración es el golpe al expulsar el CanSat? |
| Apertura del paracaídas | ¿Cuánta desaceleración soporta la estructura en ese instante? |
| Descenso | ¿A qué velocidad cae, cuánto oscila como péndulo y cuánto gira? |

Las dos primeras y la del choque de eyección son las más valiosas, porque son **datos que casi
ningún equipo de la competencia lleva**: exigen muestreo rápido y registro continuo a bordo, no
telemetría.

## 3. Por qué cambiamos de experimento

El experimento anterior buscaba detectar condiciones de incendio con un sensor de gas MQ-135. No
funcionó, y la razón es física, no de implementación:

- El sensor necesita **entre 24 y 48 horas de acondicionamiento** y varios minutos de
  estabilización. El vuelo completo dura unos tres minutos.
- Su tiempo de respuesta es de decenas de segundos. Cayendo a 5–7 m/s, un dato "tomado a 800
  metros" en realidad promedia varios cientos de metros de descenso.
- La lectura termina dominada por el viento y la humedad, no por la concentración de gas.

Es exactamente el mismo motivo por el que el equipo ya había descartado el sensor de material
particulado en junio: **un sensor químico lento no es compatible con un vuelo corto en caída
libre.** Insistir habría dado números, pero no un resultado defendible.

El experimento propuesto invierte esa relación: mide magnitudes **mecánicas**, cuyo tiempo de
respuesta es de microsegundos. El fenómeno rápido deja de ser un obstáculo y pasa a ser
justamente lo que se quiere capturar.

## 4. Entregables

1. **Perfil de aceleración** del vuelo completo, anotado por fase.
2. **Espectro de vibración** durante el encendido, con las frecuencias dominantes
   identificadas: la firma estructural del cohete.
3. **Choque de eyección y de apertura del paracaídas**, en magnitud y duración.
4. **Desempeño del paracaídas**: velocidad de descenso, frecuencia de oscilación pendular y
   giro acumulado.
5. **Índice de calidad del enlace de radio** (potencia recibida y pérdida de paquetes contra
   altitud) — la misión secundaria exigida por LASC, que **se conserva sin cambios**.

## 5. Por qué es viable en el tiempo que queda

Esta es la razón principal para elegir esta propuesta sobre otras: **el riesgo de calendario es
bajo porque casi todo el trabajo ya está hecho.**

- **Sin sensores nuevos.** El acelerómetro, el giroscopio y el barómetro ya están comprados y
  probados en protoboard.
- **Firmware escrito y compilando**, ocupando el 29 % de la memoria del microcontrolador.
- **Análisis de datos validado.** Se probó con un vuelo simulado: se inyectó una vibración de
  80 Hz y una oscilación de 0.5 Hz, y el análisis las recuperó correctamente.
- **La estación terrena no se toca**: el receptor existente sigue funcionando tal cual.
- **Todas las pruebas se pueden hacer sin cohete**: agitando el conjunto, dejándolo caer sobre
  un colchón, colgándolo de una cuerda y caminando con la estación terrena.

Lo único pendiente de compra son el módulo de memoria y la radio, que ya estaban pendientes
desde junio, más un segundo acelerómetro. El detalle está en el documento de materiales.

## 6. Valor añadido para el equipo del cohete

El reporte no sirve solo al CanSat. Las cargas de vibración y los choques que mida son
**información de diseño directa para la estructura del cohete**: hasta ahora esas cargas se
estiman, no se miden. Es un resultado que el equipo puede reutilizar en vuelos posteriores.

## 7. Riesgos y cómo se atienden

| Riesgo | Cómo se atiende |
|---|---|
| El acelerómetro se satura en el choque de eyección | Se reporta el porcentaje de muestras saturadas y se acota el pico por integración. Si se consigue a tiempo un sensor de alto rango, se añade sin modificar el diseño |
| Falla el único acelerómetro y se pierde la misión | Se instalan **dos**, con direcciones distintas en el mismo bus: cuestan poco y no requieren conexiones adicionales |
| La placa vibra por sí misma y contamina la medición | Se rediseñó el montaje con seis apoyos en vez de cuatro para subir su frecuencia propia por encima de la banda medida. Se verifica con una prueba de golpe antes de fabricar |
| Se corrompe la memoria durante el aterrizaje | El registro se escribe en bloques identificados: si uno se daña, el resto del vuelo se recupera igual |
| Falla la memoria en pleno vuelo | La telemetría por radio transmite en paralelo los valores máximos, de modo que el dato más importante llega aunque no se grabe |

## 8. Estado actual

| Componente | Estado |
|---|---|
| Diseño del experimento | Cerrado y documentado |
| Firmware de vuelo | Escrito, compilando y con diagnóstico integrado |
| Análisis de datos | Escrito y validado con vuelo simulado |
| Esquemáticos de las placas | Rediseñados y verificados sin errores |
| Trazado de las placas | Pendiente (trabajo de escritorio) |
| Compras | Pendientes: memoria, radio y segundo acelerómetro |
| Pruebas de banco | Pendientes, todas realizables sin cohete |

**Se solicita a dirección la aprobación de la propuesta y de la compra de materiales**, para
poder cerrar las pruebas de banco con margen antes de la competencia.

---

## Documentos de referencia

- `Experimento_Dinamica_Vuelo.md` — diseño técnico detallado y plan de pruebas
- `BOM_Experimento_Dinamica.md` — lista de materiales y presupuesto
- `../KiCad/IGNIS-1/docs/Rediseno_v2_Dinamica.md` — rediseño de las placas
- `../Firmware/Vuelo_Dinamica/` — firmware de vuelo y análisis de datos
