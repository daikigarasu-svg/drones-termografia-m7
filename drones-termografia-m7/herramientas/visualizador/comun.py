"""
comun.py · Lectura de datos para los visualizadores del Módulo 7.

Lee líneas CSV desde el puerto serie del ESP32 (o desde un generador de
datos de demostración) en un hilo aparte. El firmware de las prácticas
imprime primero una línea de encabezado que empieza con '# t_ms,...' con
los nombres de las columnas; después, una línea de números por muestra.
"""
import math
import queue
import random
import threading
import time

# ---------------------------------------------------------------------------
#  Generadores de datos de demostración (sin hardware)
#  Imitan la salida de cada práctica para poder probar el visualizador.
#  Son datos SINTÉTICOS, no mediciones reales.
# ---------------------------------------------------------------------------
G = 9.80665


def _demo_imu(t):
    roll = 25 * math.sin(0.6 * t)
    pitch = 15 * math.sin(0.4 * t + 1)
    r, p = math.radians(roll), math.radians(pitch)
    ax = -G * math.sin(p) + random.gauss(0, 0.15)
    ay = G * math.sin(r) * math.cos(p) + random.gauss(0, 0.15)
    az = G * math.cos(r) * math.cos(p) + random.gauss(0, 0.15)
    gx = 25 * 0.6 * math.cos(0.6 * t) + 0.8 + random.gauss(0, 0.3)
    gy = 15 * 0.4 * math.cos(0.4 * t + 1) - 0.5 + random.gauss(0, 0.3)
    gz = 1.2 + random.gauss(0, 0.3)
    return [ax, ay, az, gx, gy, gz, 28.5 + random.gauss(0, 0.05)]


class _DemoAngulos:
    """Simula la práctica 4: el ángulo del giroscopio deriva por el sesgo."""

    def __init__(self):
        self.rg = self.pg = self.yg = 0.0
        self.rc = self.pc = 0.0
        self.t_ant = None

    def __call__(self, t):
        dt = 0.02 if self.t_ant is None else t - self.t_ant
        self.t_ant = t
        roll = 30 * math.sin(0.5 * t)
        pitch = 20 * math.sin(0.3 * t)
        racc = roll + random.gauss(0, 2.5) + (8 if random.random() < 0.02 else 0)
        pacc = pitch + random.gauss(0, 2.5)
        gx = 30 * 0.5 * math.cos(0.5 * t) + 0.6
        gy = 20 * 0.3 * math.cos(0.3 * t) - 0.4
        self.rg += gx * dt
        self.pg += gy * dt
        self.yg += 0.9 * dt
        self.rc = 0.98 * (self.rc + gx * dt) + 0.02 * racc
        self.pc = 0.98 * (self.pc + gy * dt) + 0.02 * pacc
        return [racc, pacc, self.rg, self.pg, self.rc, self.pc, self.yg]


class _DemoBaro:
    def __init__(self):
        self.filt = 0.0

    def __call__(self, t):
        h = 0 if t < 5 else (2.5 if (t // 10) % 2 else 0.0)  # sube y baja 2.5 m
        h_med = h + random.gauss(0, 0.25)
        p = 1013.25 * (1 - h_med / 44330) ** 5.255 - 230
        self.filt = 0.1 * h_med + 0.9 * self.filt
        return [p, 24.0 + random.gauss(0, 0.02), h_med, self.filt]


class _DemoFusion:
    def __init__(self):
        self.h = 0.0
        self.v = 0.0
        self.t_ant = None

    def __call__(self, t):
        dt = 0.02 if self.t_ant is None else t - self.t_ant
        self.t_ant = t
        h_real = 3 * (1 - math.cos(0.3 * t))
        a_real = 3 * 0.09 * math.cos(0.3 * t)
        hb = h_real + random.gauss(0, 0.3)
        a = a_real + random.gauss(0, 0.4)
        e = hb - self.h
        self.h += (self.v + 1.4 * e) * dt
        self.v += (a + 1.0 * e) * dt
        roll = 10 * math.sin(0.7 * t)
        pitch = 8 * math.sin(0.5 * t)
        yaw = (20 * t) % 360 - 180
        alt_gps = 2240 + h_real + random.gauss(0, 2.5)
        return [roll, pitch, yaw, hb, self.h, self.v, alt_gps, 8, 2.0]


DEMOS = {
    "imu": ("t_ms,ax,ay,az,gx,gy,gz,temp", lambda: _demo_imu),
    "angulos": ("t_ms,roll_acc,pitch_acc,roll_gyro,pitch_gyro,roll_cf,pitch_cf,yaw_gyro", _DemoAngulos),
    "baro": ("t_ms,presion_hPa,temp_C,alt_rel,alt_filtrada", _DemoBaro),
    "fusion": ("t_ms,roll,pitch,yaw,alt_baro,alt_fusion,vz,alt_gps,sats,vel_gps", _DemoFusion),
}


# ---------------------------------------------------------------------------
#  Fuente de datos
# ---------------------------------------------------------------------------
class FuenteDatos:
    """Entrega (columnas, valores) desde el puerto serie o una demo."""

    def __init__(self, puerto=None, baudios=115200, demo=None, guardar=None, hz=50):
        self.columnas = None
        self.cola = queue.Queue()
        self._guardar = open(guardar, "w", encoding="utf-8") if guardar else None
        self._activo = True
        if demo:
            if demo not in DEMOS:
                raise ValueError(f"Demo desconocida '{demo}'. Opciones: {', '.join(DEMOS)}")
            hilo = threading.Thread(target=self._leer_demo, args=(demo, hz), daemon=True)
        else:
            import serial  # pyserial
            self._ser = serial.Serial(puerto, baudios, timeout=1)
            hilo = threading.Thread(target=self._leer_serie, daemon=True)
        hilo.start()

    # Procesa una línea de texto del ESP32
    def _procesar(self, linea):
        linea = linea.strip()
        if not linea:
            return
        if linea.startswith("#"):
            contenido = linea.lstrip("#").strip()
            if contenido.startswith("t_ms,"):
                self.columnas = contenido.split(",")
                if self._guardar:
                    self._guardar.write(contenido + "\n")
            else:
                print("[ESP32]", contenido)
            return
        partes = linea.split(",")
        try:
            valores = [float(x) for x in partes]
        except ValueError:
            print("[ESP32]", linea)  # mensajes de texto (avisos, errores)
            return
        if self.columnas and len(valores) == len(self.columnas):
            self.cola.put(valores)
            if self._guardar:
                self._guardar.write(linea + "\n")

    def _leer_serie(self):
        while self._activo:
            try:
                crudo = self._ser.readline()
            except Exception as exc:  # puerto desconectado
                print("Error leyendo el puerto:", exc)
                break
            self._procesar(crudo.decode("utf-8", errors="ignore"))

    def _leer_demo(self, nombre, hz):
        encabezado, fabrica = DEMOS[nombre]
        gen = fabrica()
        self._procesar("# " + encabezado)
        t0 = time.time()
        while self._activo:
            t = time.time() - t0
            valores = gen(t)
            self._procesar(",".join([str(int(t * 1000))] + [f"{v:.3f}" for v in valores]))
            time.sleep(1.0 / hz)

    def esperar_columnas(self, tiempo_max=15):
        inicio = time.time()
        while self.columnas is None:
            if time.time() - inicio > tiempo_max:
                raise TimeoutError(
                    "No llegó el encabezado '# t_ms,...'. Pulsa el botón EN del ESP32 "
                    "para reiniciarlo y revisa que la práctica cargada imprima CSV.")
            time.sleep(0.05)
        return self.columnas

    def leer_pendientes(self):
        datos = []
        while not self.cola.empty():
            datos.append(self.cola.get_nowait())
        return datos

    def cerrar(self):
        self._activo = False
        if self._guardar:
            self._guardar.close()
