# Vuelo_Dinamica — firmware de vuelo IGNIS-1

Caja negra del experimento de caracterización dinámica.
Diseño: `Documentation/Experimento_Dinamica_Vuelo.md` · Hardware: `KiCad/IGNIS-1/docs/Rediseno_v2_Dinamica.md`

| Archivo | Qué es |
|---|---|
| `Vuelo_Dinamica.ino` | Firmware del CanSat |
| `analisis_vuelo.py` | Decodificador del binario + láminas de presentación |
| `../RX_GroundStation/` | Estación terrena — **no requiere cambios**, ya parsea `seq=` |

## Qué registra

| Flujo | Tasa | Destino |
|---|---|---|
| 2 × MPU6050 (accel + gyro, crudo) | **500 Hz** | `/vueloNNN.bin` binario |
| BME280 (presión, temperatura, altitud AGL) | 25 Hz | `/vueloNNN.csv` |
| GPS, estado, picos, vibración | 25 Hz | `/vueloNNN.csv` |
| Telemetría LoRa con `seq=` | 1 Hz | radio |

Archivos numerados automáticamente: **nunca sobreescribe** un vuelo anterior.

## Compilar y subir

```bash
arduino-cli compile --fqbn esp32:esp32:esp32 Firmware/Vuelo_Dinamica/
arduino-cli upload -p /dev/ttyUSB0 --fqbn esp32:esp32:esp32 Firmware/Vuelo_Dinamica/
```

Librerías: Adafruit BME280, Adafruit Unified Sensor, TinyGPSPlus, LoRa (Sandeep Mistry).
Verificado con `esp32:esp32` 3.3.8 → 29 % de flash, 8 % de RAM.

Monitor serial (recordar el gotcha de `stty raw`: si Enter deja de funcionar, `stty sane`):

```bash
stty -F /dev/ttyUSB0 115200 raw -echo && cat /dev/ttyUSB0
```

Cada 2 s imprime: `fs` (muestreo logrado), `int1` (el que produce el MPU con su propio
reloj), ocupación del buffer, pérdidas, saturadas y bloques escritos.
**Si `fs` < 490 Hz o el buffer sube sostenido, algo va mal.**

## Analizar el vuelo

```bash
pip install numpy scipy matplotlib      # o: pacman -S python-numpy python-scipy python-matplotlib
python3 analisis_vuelo.py vuelo000.bin
```

Genera `perfil_g.png`, `espectrograma.png`, `descenso.png` y `resumen.txt`.

## Pruebas de banco antes del vuelo

Con `MODO_BANCO 1` (arriba del `.ino`) bajan los umbrales de la máquina de estados para
poder dispararla agitando el conjunto en la mesa.

| Prueba | Qué valida | Criterio |
|---|---|---|
| 30 min continuos en mesa | buffer y throughput a la SD | `perdidas` = 0 |
| Shake test con RPM conocidas | que la FFT recupere la frecuencia inyectada | pico en RPM/60 Hz |
| Tap test (placa montada) | primer modo de la placa | **> 400 Hz** (ver Rediseño §1.2) |
| Drop test al colchón | detección de choque y transición de estados | archivo íntegro tras el impacto |
| Péndulo de cuerda de 1 m | análisis de descenso | ~0.5 Hz medidos |
| Caminata con estación terrena | RSSI y pérdida de paquetes | `seq` sin huecos a corta distancia |

El pipeline completo ya se validó con un vuelo sintético: se inyectaron 80 Hz en el boost y un
péndulo de 0.5 Hz, y el análisis los recuperó como 80 Hz y 0.49 Hz (longitud equivalente
1.04 m contra 0.99 m teóricos).

## Decisiones que conviene no deshacer

- **El binario guarda enteros crudos, sin restar offsets.** La calibración se hace al arranque,
  se usa solo para la máquina de estados y se escribe en la cabecera del CSV. Así un error de
  calibración nunca destruye los datos del vuelo.
- **El barómetro se lee dentro de la tarea de muestreo**, en la holgura de cada 20º tick. Si se
  moviera a la otra tarea habría dos dueños del bus I²C: o se corrompe, o el mutex mete un
  retraso periódico de 25 Hz justo en el espectro que queremos medir.
- **El muestreo nunca espera a la SD, a LoRa ni al GPS.** Si el buffer se llena, la muestra se
  pierde y queda marcada con el bit `F_HUECO`: el hueco se reporta, no se oculta.
- **El registro lleva `dt_us`**, el periodo real medido. El jitter queda documentado en los
  datos en vez de tener que suponerlo.
- **`seq=` en el paquete LoRa es obligatorio** — la estación terrena calcula la pérdida con él.
  Los parámetros de radio se dejan en los valores por defecto (SF7/BW125) para no tener que
  tocar el receptor.
- **Se registra continuamente desde el arranque.** La máquina de estados anota las fases pero
  no decide cuándo grabar: si falla, el vuelo completo queda grabado igual.

## Pendientes

- Afinar los umbrales (`TH_BOOST_G`, `TH_CHOQUE_G`, …) con datos reales del drop test.
- Si se consigue el **H3LIS331DL** (±400 g, I²C 0x18), agregar su lectura: el MPU6050 satura a
  ±16 g y el disparo de eyección puede pasar de 50 g.
