// =============================================================================
//  Práctica 4 · IMU: ángulos de alabeo (roll) y cabeceo (pitch)
//
//  Compara tres formas de calcular el ángulo:
//    1. Solo acelerómetro: no deriva, pero es ruidoso y se "engaña" con
//       vibraciones y aceleraciones.
//    2. Solo giroscopio (integrar °/s): suave, pero deriva con el tiempo.
//    3. Filtro complementario: lo mejor de ambos.
//         ángulo = α·(ángulo + ω·dt) + (1-α)·ángulo_acelerómetro
//
//  Experimentos:
//    1. Deja el sensor quieto 1 minuto: mira cómo roll_gyro se aleja de 0.
//    2. Inclínalo 30° y regrésalo: compara la suavidad de las tres curvas.
//    3. Golpea la mesa: roll_acc salta, roll_cf casi no se mueve.
//    4. Cambia ALFA a 0.90 y a 0.995: ¿qué pasa?
//    5. yaw_gyro siempre deriva: el MPU6050 no tiene brújula para corregirlo.
//
//  Visualiza:
//    python graficar_serie.py --puerto COM3 --columnas roll_acc roll_gyro roll_cf
//    python orientacion_3d.py --puerto COM3
// =============================================================================
#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_MPU6050.h>
#include "config.h"

Adafruit_MPU6050 imu;

const float ALFA = 0.98f;        // peso del giroscopio en el filtro
const float RAD2DEG = 57.29578f;

float rollGyro = 0, pitchGyro = 0, yawGyro = 0;  // solo giroscopio
float roll = 0, pitch = 0;                       // filtro complementario
uint32_t tAnterior = 0;

// Ángulos a partir de la dirección de la gravedad
void angulosAcelerometro(float ax, float ay, float az, float &r, float &p) {
  r = atan2f(ay, az) * RAD2DEG;
  p = atan2f(-ax, sqrtf(ay * ay + az * az)) * RAD2DEG;
}

void setup() {
  Serial.begin(SERIAL_BAUD);
  delay(1500);
  Wire.begin(PIN_SDA, PIN_SCL, I2C_HZ);
  if (!imu.begin(0x68, &Wire)) {
    Serial.println("# ERROR: no se encontro el MPU6050. Ejecuta la practica 1.");
    while (true) delay(1000);
  }
  imu.setAccelerometerRange(MPU6050_RANGE_4_G);
  imu.setGyroRange(MPU6050_RANGE_500_DEG);
  imu.setFilterBandwidth(MPU6050_BAND_21_HZ);

  // Arrancamos el filtro con el ángulo del acelerómetro
  sensors_event_t a, g, t;
  imu.getEvent(&a, &g, &t);
  angulosAcelerometro(a.acceleration.x - ACC_OFFSET_X, a.acceleration.y - ACC_OFFSET_Y,
                      a.acceleration.z - ACC_OFFSET_Z, roll, pitch);
  rollGyro = roll;  pitchGyro = pitch;
  tAnterior = micros();

  Serial.println("# Practica 4 - Angulos (grados). acc=acelerometro, gyro=giroscopio, cf=filtro complementario");
  Serial.println("# t_ms,roll_acc,pitch_acc,roll_gyro,pitch_gyro,roll_cf,pitch_cf,yaw_gyro");
}

void loop() {
  static uint32_t siguiente = 0;
  if (millis() < siguiente) return;
  siguiente = millis() + 1000 / IMU_HZ;

  sensors_event_t a, g, t;
  imu.getEvent(&a, &g, &t);

  uint32_t ahora = micros();
  float dt = (ahora - tAnterior) * 1e-6f;   // segundos desde la lectura anterior
  tAnterior = ahora;

  // Lecturas corregidas con la calibración de config.h
  float ax = a.acceleration.x - ACC_OFFSET_X;
  float ay = a.acceleration.y - ACC_OFFSET_Y;
  float az = a.acceleration.z - ACC_OFFSET_Z;
  float gx = g.gyro.x * RAD2DEG - GYRO_BIAS_X;
  float gy = g.gyro.y * RAD2DEG - GYRO_BIAS_Y;
  float gz = g.gyro.z * RAD2DEG - GYRO_BIAS_Z;

  // 1) Acelerómetro
  float rollAcc, pitchAcc;
  angulosAcelerometro(ax, ay, az, rollAcc, pitchAcc);

  // 2) Giroscopio integrado (aproximación de ángulos pequeños)
  rollGyro  += gx * dt;
  pitchGyro += gy * dt;
  yawGyro   += gz * dt;

  // 3) Filtro complementario
  roll  = ALFA * (roll  + gx * dt) + (1.0f - ALFA) * rollAcc;
  pitch = ALFA * (pitch + gy * dt) + (1.0f - ALFA) * pitchAcc;

  Serial.printf("%lu,%.2f,%.2f,%.2f,%.2f,%.2f,%.2f,%.2f\n", (unsigned long)millis(),
                rollAcc, pitchAcc, rollGyro, pitchGyro, roll, pitch, yawGyro);
}
