---
title: "IGNIS-1 — Lo que encontramos al revisar el reglamento de LASC"
subtitle: "Resumen para el equipo · 15 hallazgos · 3 decisiones que hay que tomar"
author: "Equipo IGNITIA · CanSat IGNIS-1"
date: "29 de julio de 2026"
---

# IGNIS-1 — Lo que encontramos al revisar el reglamento de LASC

## En una frase

Revisamos las **96 cláusulas** del reglamento oficial de LASC contra nuestro diseño y encontramos
**15 puntos que no cumplían**. Tres ya están corregidos. Los demás necesitan decisiones del equipo
o coordinación con el equipo de cohete y con la organización.

**Ninguno es fatal. Todos son manejables si se atienden ahora.** El problema sería descubrirlos en
Brasil, donde el *Launch Readiness Review* usa exactamente estas cláusulas como lista de
verificación, y donde un rubro en rojo significa que el CanSat no vuela.

---

## Lo urgente: no comprar los radios todavía

> **El reglamento exige que la frecuencia de radio la asigne la organización de LASC** y que sea
> legal en Estados Unidos o Brasil (cláusulas ECS 9.2.4 y 9.2.5).

Todo nuestro diseño asume **433 MHz**. Esa es la banda que se usa en Europa; en América la banda
equivalente es **915 MHz**. Los módulos de una frecuencia **no se comunican con los de la otra**, y
necesitamos dos: el del CanSat y el de la estación en tierra.

Están pendientes de compra desde junio y bloquean todas las pruebas. Pero si los compramos en la
frecuencia equivocada, el par completo se vuelve inservible y perdemos el dinero **y** las semanas.

**Acción, hoy:** pedir la asignación de frecuencia a la organización. Del lado del programa el
cambio es de una línea de código; el riesgo es solo de compra.

---

## Los tres errores más importantes que ya se corrigieron

### 1. El CanSat no medía humedad — y es el único requisito científico obligatorio

El reglamento pide que la misión mida, como mínimo, **temperatura, humedad y presión del aire**.
Nuestro sensor BME280 mide las tres, estaba comprado, montado y configurado… pero **el programa
nunca leía la humedad**. Faltaban las líneas que la registraran.

Si volábamos así, no cumplíamos el objetivo mínimo de misión. **Ya está corregido y probado.**

Buena noticia asociada: el reglamento dice explícitamente que ese objetivo mínimo *"puede ser la
misión completa o parte de una misión más grande y compleja"*. **Nuestro experimento de dinámica de
vuelo es perfectamente válido**, y no hay ninguna regla que impida que se parezca a lo que mide la
computadora del cohete. La duda que teníamos queda resuelta por escrito.

### 2. El pin de seguridad estaba al revés

El *Remove Before Flight* es el pin que se retira justo antes del vuelo. El reglamento pide que
**mientras está puesto, el satélite esté apagado**, y que se retire una vez integrado al cohete.

En nuestro diseño estaba conectado al contrario: el pin tenía que estar **puesto** para que el
CanSat encendiera. Siguiendo el procedimiento del manual al pie de la letra —retirarlo tras
integrar— **el CanSat se habría apagado en la rampa de lanzamiento**, y nos habríamos enterado
después del vuelo.

**Ya está corregido**, y costó una resistencia de dos pesos. De paso quedó más seguro: antes ese
pin, que queda accesible desde fuera, llevaba la salida directa de la batería sin límite de
corriente; ahora lleva una señal de control limitada a 37 microamperes.

### 3. La batería elegida no daba las 4 horas obligatorias

El reglamento exige **4 horas de autonomía** para no desperdiciar tiempo de campaña. Habíamos
especificado una batería de 500 mAh para ahorrar 10 gramos: da **2.9 horas**. No cumple.

**Ya está corregido:** se cancela esa compra y se usa la de 1000 mAh que ya tenemos, que da
5.9 horas. Y resulta que ahorrar esos gramos nunca tuvo sentido, por lo que sigue.

---

## El dato que cambia varias decisiones: la masa

Nuestros documentos decían "**máximo 300 gramos**". El reglamento real dice:

| Form factor 1C | Valor |
|---|---|
| Diámetro | 66 mm |
| Altura | **105 mm** |
| Masa **mínima** | **200 g** |
| Masa máxima | 400 g |

Hay un **mínimo obligatorio de 200 g**, y si el CanSat armado pesa menos, **el reglamento obliga a
llevar lastre**. Nuestra electrónica pesa ~142 g.

**Consecuencia:** el problema no es ahorrar peso, es *alcanzarlo*. Todas las decisiones que
tomamos para bajar gramos quedan sin sentido —la batería chica (ya revertida) y la idea de
adelgazar las placas, que además habría dañado el experimento porque la rigidez de la placa es
parte del instrumento de medición.

---

## Las tres decisiones que tiene que tomar el equipo

### Decisión 1 — ¿Recuperación dependiente o independiente?

Es decir: ¿el CanSat se eyecta y baja con su propio paracaídas, o viaja dentro del cohete y baja
con él? **Todavía no está definido, y afecta tres cosas a la vez:**

- **La altura.** Las placas miden 100 mm y el límite del form factor es 105 mm: quedan 5 mm para
  tapas y sujeción. Pero el reglamento dice que **si la recuperación es independiente, el sistema
  de recuperación no cuenta** para esa medida. La decisión puede resolver el problema sola.
- **El experimento.** Nuestro diseño asume que el CanSat **se eyecta**: hay una fase de "eyección"
  con detección del golpe y un descenso propio de 2 a 3 minutos. Si la recuperación es dependiente,
  no hay eyección y esa fase desaparece. El experimento sigue siendo válido —mide el ambiente real
  de la carga útil, que es justo el objetivo— pero **hay que reescribir los entregables**.
- **La protección.** El reglamento exige que el satélite esté protegido del golpe del despliegue
  que inicia la electrónica del cohete.

**Se decide con el equipo de cohete.**

### Decisión 2 — ¿Cómo se accede al interruptor y a la batería?

El reglamento pide dos cosas que hoy no se cumplen por un tema de estructura, no de electrónica:

- Un **interruptor de corte manual, externo y fácilmente accesible**, que aísle la batería. El
  nuestro sí aísla la batería de verdad, pero está **dentro del sándwich de placas**. La estructura
  tiene que exponerlo sin que sobresalga del diámetro.
- Que la **batería sea fácilmente accesible** para reemplazarla. La nuestra va en el núcleo, entre
  las dos placas, detrás de seis separadores. Recargarla sí se puede sin desarmar nada; cambiarla
  no.

Moverla fuera del núcleo se puede, pero **cuesta calidad de datos**: tenerla al centro y sobre el
eje es lo que hace predecible el centro de masa, y eso es parte del diseño del experimento.

**Se decide entre estructura y experimento.**

### Decisión 3 — ¿Por dónde sale la antena?

El reglamento es explícito: las antenas van **arriba o abajo del cilindro, nunca en los costados**,
y nada puede sobresalir del diámetro mientras el CanSat esté dentro del cohete.

Nuestro conector de antena apunta hacia el costado del tubo, así que hay que definir el camino del
cable hasta una de las tapas, cuidando el radio de curvatura (un coaxial muy doblado desintoniza el
enlace de radio).

**Se decide entre estructura y radiofrecuencia.**

---

## Dos compras nuevas, por reglamento

| Qué | Por qué | Aprox. |
|---|---|---|
| **Soldadura sin plomo** | El reglamento prohíbe el plomo de forma explícita (cláusula STR 8.2.4). La soldadura común del taller lo tiene | $250 |
| **Lámina rígida de 1 mm** (FR4 o policarbonato) | El reglamento solo permite baterías de litio *"con prevención adecuada contra fuga térmica"*. Al pasar el diseño a componentes de patas atravesadas, quedan **26 puntas de pin apuntando a la batería**. La espuma no detiene una punta bajo vibración de cohete; una punción a una batería de litio es un incendio | $80 |

*Nota: la soldadura sin plomo funde más caliente y humecta peor. Conviene practicar en una placa de
prueba antes del artículo de vuelo, y no mezclar las dos aleaciones en la misma junta.*

---

## Quién hace qué

| # | Acción | Quién |
|---|---|---|
| 1 | Pedir la **asignación de frecuencia** a la organización. **No comprar radios antes** | Liderazgo de misión |
| 2 | Decidir **recuperación dependiente o independiente** | Misión + cohete |
| 3 | Confirmar el **espesor de pared del tubo** (si es mayor a 1.5 mm hay que recalcular alturas) | Estructura |
| 4 | Exponer el **interruptor de corte** al exterior | Estructura |
| 5 | Definir el **camino del cable de antena** hasta una tapa | Estructura + RF |
| 6 | Comprar **soldadura sin plomo** y **lámina rígida** | Compras |
| 7 | **Pesar** el CanSat armado y preparar lastre si no llega a 200 g | Integración |
| 8 | Verificar las **4 horas de autonomía midiendo**, no calculando | Aviónica |
| 9 | Reescribir los entregables de la **fase de descenso** con la tasa real de caída | Experimento |
| 10 | Documentar el **procedimiento de cambio de batería** | Integración |

---

## Recordatorio de calendario

El reglamento (cláusula GEN 4.4.2) exige solicitar el *Launch Readiness Review* **junto con el
cohete**. Si el satélite no se presenta al mismo tiempo que la misión de cohete, **se deniega el
lanzamiento del satélite**.

Cada rubro del LRR se califica en rojo (denegado), naranja (requiere acción), amarillo
(provisional), verde (aprobado) o gris (no aplica). **La lista de verificación se construye a partir
de las mismas cláusulas de esta revisión.**

Salimos de Guadalajara el **26 de agosto**. El hardware tiene que estar cerrado y probado antes de
esa fecha, no antes de la competencia.

---

*El detalle técnico completo de los 15 hallazgos —con la cláusula citada, la evidencia, la
corrección y la verificación— está en `Cumplimiento_LASC_SCSM.pdf` (8 páginas).*
