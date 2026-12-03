"""
graficar_serie.py · Gráficas en vivo de las prácticas del Módulo 7.

Ejemplos:
  python graficar_serie.py --puerto COM3                       (Windows)
  python graficar_serie.py --puerto /dev/ttyUSB0               (Linux)
  python graficar_serie.py --puerto COM3 --columnas ax ay az
  python graficar_serie.py --puerto COM3 --guardar vuelo1.csv
  python graficar_serie.py --demo angulos                      (sin hardware)

IMPORTANTE: cierra el monitor serie de PlatformIO antes de usar este script;
el puerto solo puede abrirlo un programa a la vez.
"""
import argparse
import collections
import sys

import matplotlib.pyplot as plt
from matplotlib.animation import FuncAnimation

from comun import DEMOS, FuenteDatos

COLORES = ["#1F4D2B", "#F28C28", "#2F6DB5", "#B3261E", "#7A5C99", "#5E6980"]


def main():
    ap = argparse.ArgumentParser(description="Gráficas en vivo desde el ESP32")
    ap.add_argument("--puerto", help="Puerto serie, p. ej. COM3 o /dev/ttyUSB0")
    ap.add_argument("--baudios", type=int, default=115200)
    ap.add_argument("--columnas", nargs="*", help="Columnas a graficar (por defecto, todas)")
    ap.add_argument("--ventana", type=float, default=10.0, help="Segundos visibles")
    ap.add_argument("--juntas", action="store_true", help="Todas las columnas en una sola gráfica")
    ap.add_argument("--guardar", help="Guarda los datos recibidos en un archivo CSV")
    ap.add_argument("--demo", choices=list(DEMOS), help="Datos sintéticos, sin hardware")
    ap.add_argument("--captura", help=argparse.SUPPRESS)  # guarda una imagen y sale (pruebas)
    args = ap.parse_args()

    if not args.puerto and not args.demo:
        ap.error("indica --puerto o --demo")

    fuente = FuenteDatos(args.puerto, args.baudios, demo=args.demo, guardar=args.guardar)
    columnas = fuente.esperar_columnas()
    print("Columnas recibidas:", ", ".join(columnas))

    elegidas = args.columnas or [c for c in columnas if c != "t_ms"][:6]
    faltan = [c for c in elegidas if c not in columnas]
    if faltan:
        sys.exit(f"Estas columnas no existen: {faltan}. Disponibles: {columnas}")
    indices = [columnas.index(c) for c in elegidas]

    max_puntos = int(args.ventana * 60)
    t = collections.deque(maxlen=max_puntos)
    series = {c: collections.deque(maxlen=max_puntos) for c in elegidas}

    n = 1 if args.juntas else len(elegidas)
    fig, ejes = plt.subplots(n, 1, sharex=True, figsize=(10, 1.8 + 1.6 * n), squeeze=False)
    ejes = ejes[:, 0]
    lineas = {}
    for i, c in enumerate(elegidas):
        ax = ejes[0] if args.juntas else ejes[i]
        (lineas[c],) = ax.plot([], [], color=COLORES[i % len(COLORES)], lw=1.6, label=c)
        ax.grid(alpha=0.3)
        if args.juntas:
            ax.legend(loc="upper left")
        else:
            ax.set_ylabel(c)
    ejes[-1].set_xlabel("tiempo (s)")
    origen = "demostración (datos sintéticos)" if args.demo else args.puerto
    fig.suptitle(f"Módulo 7 · {origen}", fontsize=12)
    fig.tight_layout()

    def actualizar(_):
        for fila in fuente.leer_pendientes():
            t.append(fila[0] / 1000.0)
            for c, i in zip(elegidas, indices):
                series[c].append(fila[i])
        if not t:
            return list(lineas.values())
        for c in elegidas:
            lineas[c].set_data(t, series[c])
        for ax in ejes:
            ax.set_xlim(max(t[0], t[-1] - args.ventana), t[-1] + 0.01)
            ax.relim()
            ax.autoscale_view(scalex=False)
        return list(lineas.values())

    anim = FuncAnimation(fig, actualizar, interval=50, cache_frame_data=False)

    if args.captura:  # modo de prueba: deja correr unos segundos y guarda la figura
        import time
        fin = time.time() + 12
        while time.time() < fin:
            actualizar(None)
            plt.pause(0.05)
        fig.savefig(args.captura, dpi=130)
    else:
        try:
            plt.show()
        finally:
            fuente.cerrar()
    del anim


if __name__ == "__main__":
    main()
