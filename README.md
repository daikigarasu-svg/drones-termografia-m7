# Drones y Termografía · Módulo 7 · Sensores con ESP32

Prácticas para entender **cómo "sienten" el mundo los drones**: IMU (acelerómetro y giroscopio), barómetro y GPS, y cómo se **fusionan** para estimar orientación, altitud y rumbo.

Cada práctica es un programa pequeño para **ESP32-S3-N16R8** (placa tipo DevKitC-1 con dos USB-C) que se compila y carga con **PlatformIO**. Los datos salen por el puerto serie en formato CSV y se pueden graficar en vivo con el **visualizador en Python** incluido.

> Curso "Drones y Termografía" · Módulo 7: Sensores y cargas útiles.

---

## 1. Material

| Componente | Modelo | Notas |
|---|---|---|
| Microcontrolador | ESP32-S3-N16R8 (16 MB flash, 8 MB PSRAM, dos USB-C) | Cable USB-C **de datos** (no solo de carga) |
| IMU | MPU6050 (módulo GY-521) | Acelerómetro + giroscopio de 3 ejes, I2C |
| Barómetro | BMP280 | Presión y temperatura, I2C |
| GPS | NEO-6M (módulo GY-NEO6MV2) | Con su antena cerámica; UART |
| Otros | Protoboard y cables dupont macho-hembra | |

## 2. Conexiones

Los dos sensores I2C comparten los mismos cables SDA y SCL.

| Módulo | Pin del módulo | Pin del ESP32 |
|---|---|---|
| **MPU6050** | VCC | 3V3 |
| | GND | GND |
| | SDA | GPIO8 |
| | SCL | GPIO9 |
| **BMP280** | VCC | 3V3 |
| | GND | GND |
| | SDA | GPIO8 |
| | SCL | GPIO9 |
| **GPS NEO-6M** | VCC | 5V (5 V del USB) |
| | GND | GND |
| | TX | GPIO18 (RX1) |
| | RX | GPIO17 (TX1) |

**Ojo:**
- Alimenta el MPU6050 y el BMP280 con **3V3**. Algunos BMP280 no toleran 5 V.
- En el GPS, **TX va a RX** y **RX va a TX** (se cruzan).
- Todas las tierras (GND) deben estar unidas.
- **No uses** GPIO35, 36 y 37 (los ocupa la PSRAM del módulo R8), GPIO19/20 (USB nativo) ni GPIO0, 3, 45 y 46 (pines de arranque).
- El LED RGB integrado está en **GPIO48** (en algunas versiones de la placa, GPIO38). Las prácticas lo usan como indicador.
- Si cambias algún pin, edítalo solo en [`include/config.h`](include/config.h).

### Los dos puertos USB-C

La placa trae dos conectores USB-C, normalmente serigrafiados así:

| Puerto | Qué es | Uso en este curso |
|---|---|---|
| **COM** (o UART) | Puente USB-serie (CH343 o CP2102) conectado a GPIO43/44 | **Úsalo siempre**: carga de programas y monitor serie |
| **USB** | USB nativo del ESP32-S3 (GPIO19/20) | Opcional. Para usarlo, descomenta `-DARDUINO_USB_CDC_ON_BOOT=1` en `platformio.ini` |

Si conectas por el puerto **USB** sin activar esa opción, el programa se carga pero **el monitor serie no muestra nada**.

El proyecto ya está configurado para la memoria del N16R8 (`qio_opi`, 16 MB, partición `default_16MB.csv`). Si tu placa es otra variante (por ejemplo N8R2), ajusta esas líneas en `platformio.ini`.

## 3. Instalación (una sola vez)

1. Instala **[Visual Studio Code](https://code.visualstudio.com/)**.
2. En VS Code, abre *Extensiones* (Ctrl+Shift+X), busca **PlatformIO IDE** e instálala. La primera vez tarda varios minutos en descargar las herramientas del ESP32.
3. Si tu computadora no reconoce la placa, instala el controlador del puente USB-serie del puerto **COM**: **CH343/CH340** (WCH) o **CP210x** (Silicon Labs). En Windows 10/11 y macOS recientes suele instalarse solo.
4. Para el visualizador: instala **[Python 3.10 o superior](https://www.python.org/downloads/)**. En Windows, marca "Add Python to PATH".

## 4. Descargar el proyecto

Si el repositorio es **privado**, primero acepta la invitación que llega al correo de tu cuenta de GitHub.

**Opción A · Desde VS Code (recomendada)**
1. Ctrl+Shift+P → `Git: Clone` → pega la dirección del repositorio.
2. Elige una carpeta y ábrela cuando VS Code lo pregunte.

**Opción B · Terminal**
```bash
git clone https://github.com/daikigarasu-svg/drones-termografia-m7.git
cd drones-termografia-m7
code .
```

**Opción C · Sin Git:** en la página del repositorio, botón verde **Code → Download ZIP**, descomprime y abre la carpeta en VS Code (*File → Open Folder*).

## 5. Cargar una práctica en el ESP32

Cada práctica es un **entorno** (`env`) de PlatformIO.

1. Conecta el ESP32-S3 por el USB-C marcado **COM**.
2. En la barra azul inferior de VS Code, haz clic en **`env:...`** y elige la práctica (por ejemplo `env:p2_imu_crudo`).
3. Haz clic en **→ (Upload)**. Si se queda en `Connecting....`, pon la placa en modo de carga: mantén **BOOT**, pulsa y suelta **RST**, y suelta **BOOT**. Luego vuelve a pulsar Upload y, al terminar, pulsa **RST**.
4. Haz clic en **🔌 (Serial Monitor)** para ver los datos a 115200 baudios.

Desde la terminal de PlatformIO:
```bash
pio run -e p2_imu_crudo -t upload
pio device monitor
```

## 6. Prácticas

| # | Entorno | Sensor | Qué aprendes |
|---|---|---|---|
| 1 | `p1_escaner_i2c` | MPU6050 + BMP280 | Comprobar conexiones y direcciones I2C |
| 2 | `p2_imu_crudo` | MPU6050 | Qué mide el acelerómetro (gravedad) y el giroscopio (°/s) |
| 3 | `p3_imu_calibracion` | MPU6050 | Sesgo del giroscopio y por qué hay que calibrar |
| 4 | `p4_imu_angulos` | MPU6050 | Roll y pitch: acelerómetro vs. giroscopio vs. filtro complementario |
| 5 | `p5_barometro` | BMP280 | Presión → altitud relativa; ruido y deriva |
| 6 | `p6_gps_nmea` | NEO-6M | El "idioma" del GPS: frases NMEA |
| 7 | `p7_gps_datos` | NEO-6M | Fix, satélites, HDOP, precisión real |
| 8 | `p8_fusion` | Los tres | Fusión: orientación, altitud baro+IMU y rumbo con GPS |

La guía detallada de cada práctica, con experimentos y preguntas, está en **[docs/practicas.md](docs/practicas.md)**.

## 7. Visualizador en Python

Grafica en vivo lo que imprime el ESP32 (prácticas 2, 4, 5 y 8).

```bash
cd herramientas/visualizador
pip install -r requirements.txt

# Gráficas en vivo (Windows: COM3, COM4...; Linux: /dev/ttyUSB0; macOS: /dev/cu.usbserial-...)
python graficar_serie.py --puerto COM3
python graficar_serie.py --puerto COM3 --columnas roll_acc roll_gyro roll_cf --juntas
python graficar_serie.py --puerto COM3 --guardar mis_datos.csv

# Dron en 3D que gira como tu IMU (prácticas 4 y 8)
python orientacion_3d.py --puerto COM3

# Sin hardware: datos de demostración (sintéticos)
python graficar_serie.py --demo angulos
python orientacion_3d.py --demo angulos
```

Demos disponibles: `imu`, `angulos`, `baro`, `fusion`.

> **Cierra el monitor serie de PlatformIO antes de abrir el visualizador.** Un puerto serie solo puede estar abierto en un programa a la vez.

## 8. Solución de problemas

| Síntoma | Causa probable | Solución |
|---|---|---|
| No aparece el puerto COM | Cable solo de carga, falta el controlador o estás en el puerto USB | Cambia el cable; usa el puerto COM; instala CH343/CH340 o CP210x |
| `Connecting....` y falla la carga | La placa no entra en modo de programación | BOOT + RST (ver sección 5) |
| Práctica 1 no encuentra nada | VCC, GND o SDA/SCL mal conectados | Revisa la tabla de conexiones |
| BMP280 no responde | Dirección 0x77 o módulo de 5 V | El código prueba 0x76 y 0x77; revisa el voltaje |
| GPS: "No llegan datos" | TX/RX invertidos | TX del GPS → GPIO18, RX del GPS → GPIO17 |
| GPS sin fix | Interiores o arranque en frío | Sal a cielo abierto y espera 1 a 5 minutos |
| Visualizador: `Access denied` / `could not open port` | El monitor serie sigue abierto | Ciérralo y vuelve a intentar |
| Visualizador no muestra nada | No llegó el encabezado `# t_ms,...` | Pulsa RST en el ESP32-S3 |

## 9. Estructura del proyecto

```
drones-termografia-m7/
├── platformio.ini            ← un entorno por práctica
├── include/config.h          ← pines, velocidades y calibración
├── src/
│   ├── p1_escaner_i2c/main.cpp
│   ├── ...
│   └── p8_fusion/main.cpp
├── herramientas/visualizador/
│   ├── graficar_serie.py
│   ├── orientacion_3d.py
│   ├── comun.py
│   └── requirements.txt
└── docs/practicas.md         ← guía de experimentos
```

Placa: ESP32-S3-N16R8 (`esp32-s3-devkitc-1`, PSRAM OPI). Probado con PlatformIO (`espressif32` 6.9, Arduino-ESP32 2.0.17), Adafruit MPU6050 2.2, Adafruit BMP280 3.0 y TinyGPSPlus 1.1.
