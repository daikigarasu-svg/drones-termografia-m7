// =============================================================================
//  Práctica 1 · Escáner I2C
//  ¿Están bien conectados el MPU6050 y el BMP280?
//
//  Qué hace: recorre las 127 direcciones del bus I2C y reporta qué
//  dispositivos responden. Se repite cada 5 segundos para que puedas mover
//  cables y ver el efecto.
//
//  Qué esperar:
//    0x68  -> MPU6050 (0x69 si el pin AD0 está en alto)
//    0x76  -> BMP280 en la mayoría de los módulos baratos (SDO a GND)
//    0x77  -> BMP280 en módulos tipo Adafruit (SDO a VCC)
// =============================================================================
#include <Arduino.h>
#include <Wire.h>
#include "config.h"

static const char *nombreDispositivo(uint8_t dir) {
  switch (dir) {
    case 0x68: return "MPU6050 (IMU)";
    case 0x69: return "MPU6050 (IMU, AD0 en alto)";
    case 0x76: return "BMP280 (barometro)";
    case 0x77: return "BMP280 (barometro, SDO en alto)";
    default:   return "desconocido";
  }
}

void setup() {
  Serial.begin(SERIAL_BAUD);
  delay(1500);  // tiempo para abrir el monitor serie
  ledEstado(false);
  Wire.begin(PIN_SDA, PIN_SCL, I2C_HZ);
  Serial.println();
  Serial.println("=== Practica 1 - Escaner I2C ===");
  Serial.printf("SDA = GPIO%d, SCL = GPIO%d\n", PIN_SDA, PIN_SCL);
}

void loop() {
  uint8_t encontrados = 0;
  bool hayIMU = false, hayBaro = false;

  Serial.println("\nBuscando dispositivos...");
  for (uint8_t dir = 1; dir < 127; dir++) {
    Wire.beginTransmission(dir);
    if (Wire.endTransmission() == 0) {
      Serial.printf("  [OK] 0x%02X  %s\n", dir, nombreDispositivo(dir));
      encontrados++;
      if (dir == 0x68 || dir == 0x69) hayIMU = true;
      if (dir == 0x76 || dir == 0x77) hayBaro = true;
    }
  }

  if (encontrados == 0) {
    Serial.println("  Ningun dispositivo. Revisa: VCC a 3V3, GND comun, SDA/SCL no invertidos.");
  }
  Serial.printf("Resumen: IMU %s | Barometro %s\n",
                hayIMU ? "SI" : "NO", hayBaro ? "SI" : "NO");

  if (hayIMU && hayBaro) ledEstado(true);       // verde: todo OK
  else if (encontrados > 0) ledColor(RGB_BRILLO, RGB_BRILLO, 0);  // ámbar: falta uno
  else ledColor(RGB_BRILLO, 0, 0);               // rojo: nada
  delay(5000);
}
