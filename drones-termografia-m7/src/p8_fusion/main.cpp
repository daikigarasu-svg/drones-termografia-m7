// =============================================================================
//  Práctica 8 · Fusión de sensores: orientación, altitud y rumbo
//
//  Ningún sensor es suficiente solo. Aquí combinamos:
//
//  1) ORIENTACIÓN (roll, pitch): filtro complementario de la práctica 4.
//
//  2) ALTITUD: barómetro + acelerómetro.
//     - El barómetro no deriva, pero es lento y ruidoso.
//     - El acelerómetro responde rápido, pero integrado dos veces deriva.
//     Usamos un observador complementario de 2.º orden:
//        e  = h_baro − h
//        h += (v + K1·e)·dt
//        v += (a_vertical + K2·e)·dt
//
//  3) RUMBO (yaw): el giroscopio Z deriva y el MPU6050 no tiene brújula.
//     Cuando el GPS se mueve a más de 1.5 m/s, su "curso sobre tierra" nos
//     da el rumbo real y corregimos lentamente el yaw.
//
//  La altitud del GPS se imprime para comparar: suele tener errores de
//  varios metros, mayores que los del barómetro en distancias cortas.
//
//  Visualiza:
//    python graficar_serie.py --puerto COM3 --columnas alt_baro alt_fusion vz
//    python orientacion_3d.py --puerto COM3 --roll roll --pitch pitch --yaw yaw
// =============================================================================
#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_BMP280.h>
#include <TinyGPSPlus.h>
#include "config.h"

Adafruit_MPU6050 imu;
Adafruit_BMP280 baro(&Wire);
HardwareSerial gpsSerial(GPS_UART);  // UART1 del ESP32-S3
TinyGPSPlus gps;

const float RAD2DEG = 57.29578f;
const float DEG2RAD = 0.0174533f;
const float ALFA = 0.98f;   // filtro complementario de orientación
const float K1 = 1.4f;      // ganancia de posición del observador de altitud
const float K2 = 1.0f;      // ganancia de velocidad (≈ constante de tiempo de 1 s)

float roll = 0, pitch = 0, yaw = 0;
float h = 0, vz = 0;        // altitud y velocidad vertical estimadas
float p0 = PRESION_NIVEL_MAR_HPA;
bool hayBaro = false;
uint32_t tAnterior = 0;

float envolver180(float ang) {
  while (ang > 180) ang -= 360;
  while (ang < -180) ang += 360;
  return ang;
}

float altitudBaro() {
  float p = baro.readPressure() / 100.0f;
  return 44330.0f * (1.0f - powf(p / p0, 1.0f / 5.255f));
}

void setup() {
  Serial.begin(SERIAL_BAUD);
  delay(1500);
  Wire.begin(PIN_SDA, PIN_SCL, I2C_HZ);
  gpsSerial.begin(GPS_BAUD, SERIAL_8N1, PIN_GPS_RX, PIN_GPS_TX);

  if (!imu.begin(0x68, &Wire)) {
    Serial.println("# ERROR: no se encontro el MPU6050. Ejecuta la practica 1.");
    while (true) delay(1000);
  }
  imu.setAccelerometerRange(MPU6050_RANGE_4_G);
  imu.setGyroRange(MPU6050_RANGE_500_DEG);
  imu.setFilterBandwidth(MPU6050_BAND_21_HZ);

  hayBaro = baro.begin(0x76) || baro.begin(0x77);
  if (hayBaro) {
    baro.setSampling(Adafruit_BMP280::MODE_NORMAL, Adafruit_BMP280::SAMPLING_X2,
                     Adafruit_BMP280::SAMPLING_X16, Adafruit_BMP280::FILTER_X16,
                     Adafruit_BMP280::STANDBY_MS_1);
    delay(200);
    double suma = 0;
    for (int i = 0; i < 50; i++) { suma += baro.readPressure() / 100.0; delay(20); }
    p0 = suma / 50.0;
  } else {
    Serial.println("# AVISO: sin BMP280; la altitud solo usara el acelerometro (derivara).");
  }

  // Orientación inicial desde el acelerómetro
  sensors_event_t a, g, t;
  imu.getEvent(&a, &g, &t);
  roll  = atan2f(a.acceleration.y, a.acceleration.z) * RAD2DEG;
  pitch = atan2f(-a.acceleration.x, sqrtf(a.acceleration.y * a.acceleration.y +
                                          a.acceleration.z * a.acceleration.z)) * RAD2DEG;
  tAnterior = micros();

  Serial.println("# Practica 8 - Fusion. Angulos en grados, alturas en m, vz en m/s");
  Serial.println("# t_ms,roll,pitch,yaw,alt_baro,alt_fusion,vz,alt_gps,sats,vel_gps");
}

void loop() {
  while (gpsSerial.available()) gps.encode(gpsSerial.read());

  static uint32_t siguiente = 0;
  if (millis() < siguiente) return;
  siguiente = millis() + 1000 / IMU_HZ;

  uint32_t ahora = micros();
  float dt = (ahora - tAnterior) * 1e-6f;
  tAnterior = ahora;

  // ---- 1) Orientación --------------------------------------------------
  sensors_event_t a, g, t;
  imu.getEvent(&a, &g, &t);
  float ax = a.acceleration.x - ACC_OFFSET_X;
  float ay = a.acceleration.y - ACC_OFFSET_Y;
  float az = a.acceleration.z - ACC_OFFSET_Z;
  float gx = g.gyro.x * RAD2DEG - GYRO_BIAS_X;
  float gy = g.gyro.y * RAD2DEG - GYRO_BIAS_Y;
  float gz = g.gyro.z * RAD2DEG - GYRO_BIAS_Z;

  float rollAcc  = atan2f(ay, az) * RAD2DEG;
  float pitchAcc = atan2f(-ax, sqrtf(ay * ay + az * az)) * RAD2DEG;
  roll  = ALFA * (roll  + gx * dt) + (1 - ALFA) * rollAcc;
  pitch = ALFA * (pitch + gy * dt) + (1 - ALFA) * pitchAcc;
  yaw   = envolver180(yaw + gz * dt);

  // ---- 3) Rumbo con GPS (solo si nos movemos) --------------------------
  bool gpsValido = gps.location.isValid() && gps.location.age() < 2000;
  float velGps = gpsValido ? gps.speed.mps() : 0;
  if (gpsValido && velGps > 1.5f && gps.course.isValid()) {
    float rumboGps = envolver180(gps.course.deg());
    yaw = envolver180(yaw + 0.02f * envolver180(rumboGps - yaw));
  }

  // ---- 2) Altitud --------------------------------------------------------
  // Proyectamos la aceleración medida sobre la vertical y restamos g
  float r = roll * DEG2RAD, p = pitch * DEG2RAD;
  float aVertical = -sinf(p) * ax + sinf(r) * cosf(p) * ay + cosf(r) * cosf(p) * az - GRAVEDAD;

  float hBaro = hayBaro ? altitudBaro() : h;
  float e = hBaro - h;
  h  += (vz + K1 * e) * dt;
  vz += (aVertical + K2 * e) * dt;

  float altGps = (gpsValido && gps.altitude.isValid()) ? gps.altitude.meters() : NAN;
  unsigned long sats = gps.satellites.isValid() ? gps.satellites.value() : 0;

  Serial.printf("%lu,%.2f,%.2f,%.1f,%.2f,%.2f,%.2f,%.1f,%lu,%.2f\n", (unsigned long)millis(),
                roll, pitch, yaw, hBaro, h, vz, altGps, sats, velGps);
}
