// =============================================================================
//  Práctica 2 · IMU: lecturas crudas del MPU6050
//
//  Qué hace: lee acelerómetro (m/s²), giroscopio (°/s) y temperatura a 50 Hz
//  y los imprime como CSV. La primera línea, que empieza con '#', da los
//  nombres de las columnas para el visualizador en Python.
//
//  Experimentos:
//    1. Sensor quieto y plano: az ≈ +9.8 m/s² (la gravedad), ax ≈ ay ≈ 0.
//    2. Gíralo 90° sobre un costado: la gravedad "pasa" a ax o ay.
//    3. Gíralo rápido: el giroscopio marca la velocidad angular; al
//       detenerte vuelve a ~0 (pero no exactamente: eso es el sesgo).
//    4. Golpea suavemente la mesa: mira cómo la vibración ensucia ax, ay, az.
//
//  Visualiza:  python graficar_serie.py --puerto COM3 --columnas ax ay az
// =============================================================================
#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_MPU6050.h>
#include "config.h"

Adafruit_MPU6050 imu;

void setup() {
  Serial.begin(SERIAL_BAUD);
  delay(1500);
  Wire.begin(PIN_SDA, PIN_SCL, I2C_HZ);

  if (!imu.begin(0x68, &Wire)) {
    Serial.println("# ERROR: no se encontro el MPU6050. Ejecuta la practica 1.");
    while (true) delay(1000);
  }
  // Rangos: suficientes para un dron en vuelo normal
  imu.setAccelerometerRange(MPU6050_RANGE_4_G);   // ±4 g
  imu.setGyroRange(MPU6050_RANGE_500_DEG);        // ±500 °/s
  imu.setFilterBandwidth(MPU6050_BAND_21_HZ);     // filtro pasa-bajas interno

  Serial.println("# Practica 2 - IMU crudo (unidades: m/s2, grados/s, C)");
  Serial.println("# t_ms,ax,ay,az,gx,gy,gz,temp");
}

void loop() {
  static uint32_t siguiente = 0;
  const uint32_t periodo = 1000 / IMU_HZ;
  if (millis() < siguiente) return;
  siguiente = millis() + periodo;

  sensors_event_t a, g, temp;
  imu.getEvent(&a, &g, &temp);

  // La librería entrega el giroscopio en rad/s; lo pasamos a °/s
  const float RAD2DEG = 57.29578f;
  Serial.printf("%lu,%.3f,%.3f,%.3f,%.2f,%.2f,%.2f,%.1f\n",
                (unsigned long)millis(),
                a.acceleration.x, a.acceleration.y, a.acceleration.z,
                g.gyro.x * RAD2DEG, g.gyro.y * RAD2DEG, g.gyro.z * RAD2DEG,
                temp.temperature);
}
