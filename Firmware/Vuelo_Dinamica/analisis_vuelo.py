#!/usr/bin/env python3
"""
IGNIS-1 — Analisis del vuelo (decodificador + laminas de presentacion)

Uso:
    python3 analisis_vuelo.py vuelo000.bin [vuelo000.csv]

Genera en el directorio actual:
    perfil_g.png        aceleracion vs tiempo, anotada por fase
    espectrograma.png   espectrograma del vuelo + FFT del boost
    descenso.png        altitud, tasa de caida y oscilacion pendular
    resumen.txt         numeros para el reporte

Formato del binario (ver Vuelo_Dinamica.ino):
    bloque = cabecera de 32 B + n_reg registros de 32 B
    cabecera: magic 'IGN1' | n_bloque | t_us | n_reg | flags | perdidas | saturadas | 8 B
    registro: t_us | a1[3] g1[3] | a2[3] g2[3] | estado | flags | dt_us
"""
import sys, struct
import numpy as np

MAGIC = b'IGN1'
CAB = struct.Struct('<4sIIHHII8s')      # 32 B
REG = struct.Struct('<I12h2B H')        # 32 B
LSB_G, LSB_DPS = 2048.0, 16.4
ESTADOS = ['PAD', 'BOOST', 'COAST', 'DESC', 'LAND']

# numpy 2 renombro trapz -> trapezoid
integrar = getattr(np, 'trapezoid', None) or np.trapz


def leer_bin(path):
    """Decodifica saltando bloques corruptos: un bloque malo no mata el vuelo."""
    raw = open(path, 'rb').read()
    regs, off, malos = [], 0, 0
    while off + CAB.size <= len(raw):
        magic, nblk, t_us, nreg, flags, perd, sat, _ = CAB.unpack_from(raw, off)
        if magic != MAGIC or not (0 < nreg <= 127):
            # resincroniza buscando el siguiente magic
            nxt = raw.find(MAGIC, off + 1)
            malos += 1
            if nxt < 0:
                break
            off = nxt
            continue
        cuerpo = off + CAB.size
        fin = cuerpo + nreg * REG.size
        if fin > len(raw):
            break                        # bloque truncado (corte de energia)
        for i in range(nreg):
            regs.append(REG.unpack_from(raw, cuerpo + i * REG.size))
        off = fin
    if malos:
        print(f"  aviso: {malos} bloque(s) corrupto(s) saltado(s)")
    if not regs:
        sys.exit("binario sin registros validos")

    d = np.array(regs, dtype=np.int64)
    t = destorcer(d[:, 0])
    return {
        't': (t - t[0]) / 1e6,                       # s desde el primer registro
        'a1': d[:, 1:4] / LSB_G,   'g1': d[:, 4:7] / LSB_DPS,
        'a2': d[:, 7:10] / LSB_G,  'g2': d[:, 10:13] / LSB_DPS,
        'estado': d[:, 13].astype(np.uint8),
        'flags': d[:, 14].astype(np.uint8),
        'dt': d[:, 15] / 1e6,
        'perdidas': perd, 'saturadas': sat,
    }


def destorcer(t_us):
    """micros() de 32 bits desborda cada 71.6 min; reconstruye el tiempo monotono."""
    t = t_us.astype(np.int64)
    saltos = np.where(np.diff(t) < -(2 ** 31))[0]
    for i in saltos:
        t[i + 1:] += 2 ** 32
    return t


def fases(v):
    """Instante de entrada a cada estado."""
    out = {}
    e = v['estado']
    for i in range(1, len(e)):
        if e[i] != e[i - 1]:
            out[ESTADOS[e[i]]] = v['t'][i]
    return out


def main():
    import matplotlib
    matplotlib.use('Agg')
    import matplotlib.pyplot as plt
    from scipy import signal

    v = leer_bin(sys.argv[1])
    t, a1 = v['t'], v['a1']
    mag = np.linalg.norm(a1, axis=1)
    fs = 1.0 / np.median(v['dt'])
    ph = fases(v)
    R = []

    R.append(f"muestras           {len(t)}")
    R.append(f"duracion           {t[-1]:.1f} s")
    R.append(f"fs mediana         {fs:.1f} Hz")
    R.append(f"jitter (p95 de dt) {np.percentile(v['dt'],95)*1e6:.0f} us  (nominal {1e6/fs:.0f} us)")
    R.append(f"muestras perdidas  {v['perdidas']} ({100*v['perdidas']/max(1,len(t)+v['perdidas']):.2f} %)")
    R.append(f"muestras saturadas {v['saturadas']} ({100*v['saturadas']/max(1,len(t)):.2f} %)")
    R.append(f"|a| maximo         {mag.max():.2f} g" +
             ("   *** SATURADO: el pico real es mayor ***" if v['saturadas'] else ""))
    R.append("fases: " + "  ".join(f"{k}@{s:.2f}s" for k, s in ph.items()))

    # --- lamina 1: perfil g ---
    fig, ax = plt.subplots(2, 1, figsize=(13, 7), sharex=True)
    ax[0].plot(t, mag, lw=0.4, color='#1f4e79')
    ax[0].set_ylabel('|a| (g)'); ax[0].set_title('Perfil de aceleracion')
    ax[1].plot(t, np.linalg.norm(v['g1'], axis=1), lw=0.4, color='#a03030')
    ax[1].set_ylabel('|w| (deg/s)'); ax[1].set_xlabel('t (s)')
    for k, s in ph.items():
        for a in ax:
            a.axvline(s, color='k', ls='--', lw=0.8)
        ax[0].annotate(k, (s, ax[0].get_ylim()[1]), rotation=90,
                       va='top', fontsize=8)
    for a in ax:
        a.grid(alpha=.3)
    fig.tight_layout(); fig.savefig('perfil_g.png', dpi=140); plt.close(fig)

    # --- lamina 2: vibracion ---
    fig, ax = plt.subplots(1, 2, figsize=(13, 5))
    f, tt, Sxx = signal.spectrogram(mag - mag.mean(), fs, nperseg=256)
    ax[0].pcolormesh(tt, f, 10 * np.log10(Sxx + 1e-12), shading='gouraud')
    ax[0].set_ylabel('Hz'); ax[0].set_xlabel('t (s)'); ax[0].set_title('Espectrograma')

    if 'BOOST' in ph:
        t0 = ph['BOOST']
        t1 = ph.get('COAST', t0 + 4)
        m = (t >= t0) & (t <= t1)
        if m.sum() > 256:
            fw, Pw = signal.welch(mag[m] - mag[m].mean(), fs, nperseg=256)
            ax[1].semilogy(fw, Pw, color='#1f4e79')
            picos, _ = signal.find_peaks(Pw, prominence=Pw.max() / 20)
            top = sorted(picos, key=lambda i: -Pw[i])[:5]
            R.append("frecuencias dominantes del boost (Hz): " +
                     ", ".join(f"{fw[i]:.0f}" for i in top))
            for i in top:
                ax[1].axvline(fw[i], color='r', ls=':', lw=.8)
    ax[1].axvline(184, color='gray', ls='--', lw=1)
    ax[1].set_title('FFT del boost (linea gris = DLPF 184 Hz)')
    ax[1].set_xlabel('Hz'); ax[1].grid(alpha=.3)
    fig.tight_layout(); fig.savefig('espectrograma.png', dpi=140); plt.close(fig)

    # --- lamina 3: descenso ---
    if 'DESC' in ph:
        m = (t >= ph['DESC']) & (t <= ph.get('LAND', t[-1]))
        if m.sum() > 512:
            gz = v['g1'][m, 2] - v['g1'][m, 2].mean()
            fp, Pp = signal.welch(gz, fs, nperseg=min(4096, m.sum()))
            banda = (fp > 0.1) & (fp < 2.0)
            f_pend = fp[banda][np.argmax(Pp[banda])]
            R.append(f"frecuencia pendular medida  {f_pend:.2f} Hz "
                     f"-> longitud equivalente {9.81/(2*np.pi*f_pend)**2:.2f} m")
            R.append(f"giro acumulado              {integrar(v['g1'][m,2], t[m])/360:.1f} vueltas")
            fig, ax = plt.subplots(1, 2, figsize=(13, 4.5))
            ax[0].plot(t[m], np.linalg.norm(v['a1'][m], axis=1), lw=.4)
            ax[0].set_title('|a| en descenso'); ax[0].set_xlabel('t (s)'); ax[0].set_ylabel('g')
            ax[1].semilogy(fp[banda], Pp[banda])
            ax[1].axvline(f_pend, color='r', ls=':')
            ax[1].set_title(f'Oscilacion pendular: {f_pend:.2f} Hz')
            ax[1].set_xlabel('Hz')
            for a in ax:
                a.grid(alpha=.3)
            fig.tight_layout(); fig.savefig('descenso.png', dpi=140); plt.close(fig)

    # --- doble acelerometro: valida el gyro con los acelerometros ---
    if not (v['flags'] & 0x10).all():
        dif = np.linalg.norm(v['a2'] - v['a1'], axis=1)
        R.append(f"|a2-a1| mediana {np.median(dif):.3f} g  p99 {np.percentile(dif,99):.2f} g")
        R.append("  (con d=34 mm: (a2-a1)/d mide aceleracion angular y el termino w^2)")

    open('resumen.txt', 'w').write("\n".join(R) + "\n")
    print("\n".join(R))
    print("\nlaminas: perfil_g.png espectrograma.png descenso.png")


if __name__ == '__main__':
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    main()
