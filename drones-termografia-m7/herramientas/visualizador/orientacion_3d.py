"""
orientacion_3d.py · Dibuja un dron en 3D que gira como el IMU.

Ejemplos:
  python orientacion_3d.py --puerto COM3                    (práctica 4)
  python orientacion_3d.py --puerto COM3 --roll roll --pitch pitch --yaw yaw   (práctica 8)
  python orientacion_3d.py --demo angulos                   (sin hardware)

Convención de ejes (la misma del firmware):
  x hacia el frente, y hacia la izquierda, z hacia arriba.
  roll  = giro sobre x  ·  pitch = giro sobre y  ·  yaw = giro sobre z
"""
import argparse
import math

import matplotlib.pyplot as plt
import numpy as np
from matplotlib.animation import FuncAnimation

from comun import DEMOS, FuenteDatos


def matriz_rotacion(roll, pitch, yaw):
    r, p, y = map(math.radians, (roll, pitch, yaw))
    rx = np.array([[1, 0, 0], [0, math.cos(r), -math.sin(r)], [0, math.sin(r), math.cos(r)]])
    ry = np.array([[math.cos(p), 0, math.sin(p)], [0, 1, 0], [-math.sin(p), 0, math.cos(p)]])
    rz = np.array([[math.cos(y), -math.sin(y), 0], [math.sin(y), math.cos(y), 0], [0, 0, 1]])
    return rz @ ry @ rx


def elegir(columnas, preferidas):
    for c in preferidas:
        if c in columnas:
            return c
    return None


def main():
    ap = argparse.ArgumentParser(description="Orientación 3D del IMU")
    ap.add_argument("--puerto")
    ap.add_argument("--baudios", type=int, default=115200)
    ap.add_argument("--roll")
    ap.add_argument("--pitch")
    ap.add_argument("--yaw")
    ap.add_argument("--demo", choices=list(DEMOS))
    ap.add_argument("--captura", help=argparse.SUPPRESS)
    args = ap.parse_args()
    if not args.puerto and not args.demo:
        ap.error("indica --puerto o --demo")

    fuente = FuenteDatos(args.puerto, args.baudios, demo=args.demo)
    columnas = fuente.esperar_columnas()
    c_roll = args.roll or elegir(columnas, ["roll_cf", "roll"])
    c_pitch = args.pitch or elegir(columnas, ["pitch_cf", "pitch"])
    c_yaw = args.yaw or elegir(columnas, ["yaw", "yaw_gyro"])
    if not c_roll or not c_pitch:
        raise SystemExit(f"No encuentro columnas de roll/pitch en {columnas}. "
                         "Carga la práctica 4 u 8, o usa --roll y --pitch.")
    i_r, i_p = columnas.index(c_roll), columnas.index(c_pitch)
    i_y = columnas.index(c_yaw) if c_yaw else None
    print(f"Usando roll={c_roll}, pitch={c_pitch}, yaw={c_yaw or '0'}")

    # Geometría del quad en X (unidades arbitrarias)
    brazos = np.array([[1, -1, 0], [1, 1, 0], [-1, 1, 0], [-1, -1, 0]]) * 0.7
    colores = ["#F28C28", "#F28C28", "#2F6DB5", "#2F6DB5"]  # frente naranja

    fig = plt.figure(figsize=(7, 7))
    ax = fig.add_subplot(111, projection="3d")
    estado = {"roll": 0.0, "pitch": 0.0, "yaw": 0.0}

    def dibujar():
        ax.cla()
        R = matriz_rotacion(estado["roll"], estado["pitch"], estado["yaw"])
        for punta, col in zip(brazos, colores):
            q = R @ punta
            ax.plot([0, q[0]], [0, q[1]], [0, q[2]], color=col, lw=5)
            ax.scatter(*q, color=col, s=350, alpha=0.6)
        frente = R @ np.array([1.2, 0, 0])
        ax.quiver(0, 0, 0, *frente, color="#1F4D2B", lw=2, arrow_length_ratio=0.15)
        ax.set_xlim(-1.2, 1.2); ax.set_ylim(-1.2, 1.2); ax.set_zlim(-1.2, 1.2)
        ax.set_xlabel("x (frente)"); ax.set_ylabel("y (izquierda)"); ax.set_zlabel("z (arriba)")
        ax.set_title(f"roll {estado['roll']:6.1f}°   pitch {estado['pitch']:6.1f}°   "
                     f"yaw {estado['yaw']:6.1f}°", fontsize=12)

    def actualizar(_):
        datos = fuente.leer_pendientes()
        if datos:
            fila = datos[-1]
            estado["roll"], estado["pitch"] = fila[i_r], fila[i_p]
            estado["yaw"] = fila[i_y] if i_y is not None else 0.0
        dibujar()

    anim = FuncAnimation(fig, actualizar, interval=60, cache_frame_data=False)
    if args.captura:
        import time
        fin = time.time() + 4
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
