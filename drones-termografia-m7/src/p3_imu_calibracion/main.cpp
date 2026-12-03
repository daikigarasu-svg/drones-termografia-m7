// =============================================================================
//  Práctica 3 · IMU: calibración
//
//  Por qué: un giroscopio quieto debería marcar 0 °/s, pero marca un valor
//  pequeño constante (sesgo o "bias"). Si se integra para obtener ángulos,
//  ese sesgo se acumula y el ángulo "deriva". El acelerómetro también tiene
//  pequeños desfases.
//
//  Cómo usarla:
//    1. Coloca el sensor sobre una superficie plana y NO lo muevas.
//    2. Abre el monitor serie y espera la cuenta regresiva.
//    3. Copia las líneas #define que aparecen al final en include/config.h.
//    4. Repite: el sesgo cambia con la temperatura, así que calibra con el
//       sensor ya encendido unos minutos.
// =============================================================================
#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_MPU6050.h>
#include "config.h"

Adafruit_MPU6050 imu;
const int MUESTRAS = 1000;  // ~10 s a 100 Hz

void calibrar() {
  double sgx = 0, sgy = 0, sgz = 0, sax = 0, say = 0, saz = 0;
  double sgx2 = 0;  // para estimar el ruido del giroscopio X
  const float RAD2DEG = 57.29578f;

  Serial.println("Midiendo... no muevas el sensor.");
  for (int i = 0; i < MUESTRAS; i++) {
    sensors_event_t a, g, t;
    imu.getEvent(&a, &g, &t);
    float gx = g.gyro.x * RAD2DEG;
    sgx += gx;  sgx2 += gx * gx;
    sgy += g.gyro.y * RAD2DEG;
    sgz += g.gyro.z * RAD2DEG;
    sax += a.acceleration.x;
    say += a.acceleration.y;
    saz += a.acceleration.z;
    if (i % 100 == 0) Serial.print(".");
    delay(10);
  }
  Serial.println();

  float bgx = sgx / MUESTRAS, bgy = sgy / MUESTRAS, bgz = sgz / MUESTRAS;
  float max_ = sax / MUESTRAS, may = say / MUESTRAS, maz = saz / MUESTRAS;
  float ruidoGx = sqrt(sgx2 / MUESTRAS - bgx * bgx);

  // Con el sensor plano esperamos (0, 0, +g)
  float offX = max_, offY = may, offZ = maz - GRAVEDAD;

  Serial.println("\n--- Resultados ---");
  Serial.printf("Sesgo del giroscopio: X=%.3f  Y=%.3f  Z=%.3f  grados/s\n", bgx, bgy, bgz);
  Serial.printf("Ruido del giroscopio X (desv. estandar): %.3f grados/s\n", ruidoGx);
  Serial.printf("Acelerometro promedio: X=%.3f  Y=%.3f  Z=%.3f  m/s2\n", max_, may, maz);
  Serial.printf("Deriva si no se corrige el sesgo Z: %.1f grados por minuto\n", bgz * 60.0f);

  Serial.println("\nCopia estas lineas en include/config.h:");
  Serial.printf("#define GYRO_BIAS_X %.4ff\n", bgx);
  Serial.printf("#define GYRO_BIAS_Y %.4ff\n", bgy);
  Serial.printf("#define GYRO_BIAS_Z %.4ff\n", bgz);
  Serial.printf("#define ACC_OFFSET_X %.4ff\n", offX);
  Serial.printf("#define ACC_OFFSET_Y %.4ff\n", offY);
  Serial.printf("#define ACC_OFFSET_Z %.4ff\n", offZ);
  Serial.println("\nPulsa el boton RST para repetir.");
}

void setup() {
  Serial.begin(SERIAL_BAUD);
  delay(1500);
  Wire.begin(PIN_SDA, PIN_SCL, I2C_HZ);
  if (!imu.begin(0x68, &Wire)) {
    Serial.println("ERROR: no se encontro el MPU6050. Ejecuta la practica 1.");
    while (true) delay(1000);
  }
  imu.setAccelerometerRange(MPU6050_RANGE_4_G);
  imu.setGyroRange(MPU6050_RANGE_500_DEG);
  imu.setFilterBandwidth(MPU6050_BAND_21_HZ);

  Serial.println("\n=== Practica 3 - Calibracion del IMU ===");
  for (int s = 5; s > 0; s--) {
    Serial.printf("Inicia en %d s (deja el sensor plano y quieto)\n", s);
    delay(1000);
  }
  calibrar();
}

void loop() {}
