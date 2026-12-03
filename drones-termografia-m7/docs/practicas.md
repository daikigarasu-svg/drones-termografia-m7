# Guía de prácticas · Módulo 7

Cada práctica dura de 5 a 15 minutos. Antes de empezar, verifica las conexiones con la **práctica 1**.

---

## Práctica 1 · Escáner I2C

**Objetivo:** confirmar que el ESP32 "ve" al MPU6050 y al BMP280.

**Resultado esperado:**
```
  [OK] 0x68  MPU6050 (IMU)
  [OK] 0x76  BMP280 (barometro)
Resumen: IMU SI | Barometro SI
```
El LED RGB de la placa se pone **verde** si responden ambos sensores, **ámbar** si solo responde uno y **rojo** si no encuentra ninguno.

**Prueba:** desconecta el cable SDA y espera 5 s. ¿Qué pasa? Vuelve a conectarlo.

---

## Práctica 2 · IMU: lecturas crudas

**Objetivo:** entender qué mide cada sensor del MPU6050.

| Experimento | Qué observar |
|---|---|
| Sensor plano y quieto | `az ≈ +9.8 m/s²`, `ax ≈ ay ≈ 0`. El acelerómetro mide la **gravedad**. |
| Gíralo 90° sobre su lado | La gravedad pasa a `ax` o `ay`. |
| Gíralo rápido y detente | `gx`, `gy`, `gz` marcan °/s mientras giras y regresan a casi 0. |
| Golpea la mesa | Picos en `ax`, `ay`, `az`: así se ve la **vibración**. |

**Visualiza:** `python graficar_serie.py --puerto COM3 --columnas ax ay az`

**Preguntas:**
1. Si el dron estuviera en caída libre, ¿cuánto marcaría `az`?
2. ¿Por qué el giroscopio no marca exactamente 0 cuando está quieto?

---

## Práctica 3 · Calibración

**Objetivo:** medir el sesgo del giroscopio y corregirlo.

1. Deja el sensor plano y quieto (sin tocar la mesa).
2. Espera la cuenta regresiva y la medición de unos 10 s.
3. Copia las líneas `#define ...` que aparecen en [`include/config.h`](../include/config.h).

**Observa** la línea *"Deriva si no se corrige el sesgo Z: X grados por minuto"*. Ese es el error que acumularía el rumbo de un dron sin brújula.

**Pregunta:** el sesgo cambia con la temperatura. ¿Qué harías en un dron real antes de despegar? *(Pista: los controladores de vuelo calibran el giroscopio en cada arranque, con el dron quieto.)*

---

## Práctica 4 · Ángulos y filtro complementario

**Objetivo:** comparar tres formas de calcular roll y pitch.

```
ángulo_cf = α · (ángulo_cf + ω · dt) + (1 − α) · ángulo_acelerómetro      α = 0.98
```

| Experimento | Qué observar |
|---|---|
| Quieto 1 minuto | `roll_gyro` se aleja de 0 (deriva); `roll_acc` y `roll_cf` no. |
| Inclina 30° y regresa | `roll_acc` es ruidoso; `roll_gyro` suave pero desplazado; `roll_cf` suave y correcto. |
| Golpea la mesa | `roll_acc` salta; `roll_cf` casi no se mueve. |
| Cambia `ALFA` a 0.90 y 0.995 | Con 0.90 el filtro sigue el ruido; con 0.995 tarda en corregir la deriva. |
| Gira sobre el eje vertical | `yaw_gyro` cambia, pero nunca se corrige: el MPU6050 no tiene brújula. |

**Visualiza:**
```bash
python graficar_serie.py --puerto COM3 --columnas roll_acc roll_gyro roll_cf --juntas
python orientacion_3d.py --puerto COM3
```

---

## Práctica 5 · Barómetro

**Objetivo:** convertir presión en altitud relativa al punto de despegue.

```
h = 44330 · (1 − (p / p0)^(1/5.255))      p0 = presión al arrancar
```

| Experimento | Qué observar |
|---|---|
| Quieto en la mesa | `alt_rel` oscila unos decímetros: es el **ruido**. `alt_filtrada` es más estable. |
| Del piso a la mesa (≈ 0.75 m) o un piso de escaleras (≈ 3 m) | ¿La diferencia coincide con la altura real? |
| Sopla o acerca un ventilador | El flujo de aire cambia la presión: así afectan las hélices al barómetro de un dron. |
| Déjalo 10 minutos | La altura "deriva" porque cambia la presión atmosférica. |

**Pregunta:** ¿por qué los controladores de vuelo cubren el barómetro con un trozo de espuma?

---

## Práctica 6 · Tramas NMEA

**Objetivo:** ver los datos crudos del GPS.

Frase GGA de ejemplo con fix:
```
$GPGGA,183512.00,1923.45678,N,09908.12345,W,1,08,1.02,2240.5,M,-9.1,M,,*hh
          hora       latitud      longitud  │ │   │    altitud
                                            │ │   └ HDOP
                                            │ └ satélites usados
                                            └ calidad: 0 = sin fix, 1 = GPS
```
Formato de latitud NMEA: `1923.45678` = 19° 23.45678' → 19 + 23.45678/60 = **19.390946°**.

**Prueba:** ve dentro y fuera del edificio. ¿Cuántos satélites aparecen en las frases `$GPGSV`?

---

## Práctica 7 · Posición y precisión

**Objetivo:** medir la precisión real del GPS.

| Experimento | Qué anotar |
|---|---|
| Arranque en frío | Segundos hasta "Primer fix". |
| Quieto 5 minutos | Valor máximo de "Distancia al despegue" (debería ser 0). |
| Junto a una pared vs. a cielo abierto | Satélites y HDOP. |
| Camina 50 m en línea recta | Distancia que reporta vs. distancia real. |

**Pregunta:** si el GPS tiene unos 2.5 m de error horizontal, ¿basta para aterrizar un dron sobre una plataforma de 1 m? ¿Qué tecnología lo mejora? *(Pista: RTK.)*

---

## Práctica 8 · Fusión de sensores

**Objetivo:** ver cómo un sensor compensa las debilidades de otro.

| Estimación | Sensores | Qué aporta cada uno |
|---|---|---|
| Roll, pitch | Giroscopio + acelerómetro | Giroscopio: suavidad. Acelerómetro: referencia sin deriva. |
| Altitud | Barómetro + acelerómetro | Barómetro: sin deriva. Acelerómetro: respuesta rápida. |
| Rumbo (yaw) | Giroscopio + curso del GPS | Giroscopio: corto plazo. GPS: corrige cuando el dron avanza a más de 1.5 m/s. |

| Experimento | Qué observar |
|---|---|
| Sube y baja el circuito 1 m | `alt_fusion` sigue a `alt_baro` con menos ruido; `vz` marca la velocidad vertical. |
| Compara `alt_gps` y `alt_fusion` | La altitud del GPS tiene errores de varios metros. |
| Camina con el circuito al aire libre | `yaw` se ajusta al rumbo del GPS cuando avanzas. |

**Visualiza:**
```bash
python graficar_serie.py --puerto COM3 --columnas alt_baro alt_fusion vz
python orientacion_3d.py --puerto COM3 --roll roll --pitch pitch --yaw yaw
```

**Para pensar:** un controlador de vuelo real (ArduPilot, PX4) usa un **filtro de Kalman extendido (EKF)** con los mismos sensores, más brújula. La idea es la misma: confiar más en cada sensor justo en lo que hace bien.
