// =============================================================================
//  config.h · Configuración compartida por todas las prácticas
//  Drones y Termografía · Módulo 7
//
//  Si cambias de placa o de cableado, solo edita este archivo.
// =============================================================================
#pragma once

// ---------------------------------------------------------------------------
//  Pines (ESP32-S3-N16R8, placa tipo DevKitC-1 con dos USB-C)
//
//  NO uses estos GPIO para sensores:
//    GPIO35, 36, 37  -> ocupados por la PSRAM octal (módulo R8)
//    GPIO19, 20      -> D-/D+ del puerto USB nativo
//    GPIO0, 3, 45, 46 -> pines de arranque (strapping)
//    GPIO43, 44      -> TX0/RX0 del puerto "COM" (monitor serie)
// ---------------------------------------------------------------------------
// Bus I2C compartido por el MPU6050 y el BMP280 (pines I2C por defecto del S3)
#define PIN_SDA 8
#define PIN_SCL 9
#define I2C_HZ  400000      // 400 kHz (modo rápido)

// GPS NEO-6M en la UART1 del ESP32-S3 (el S3 permite asignarla a casi cualquier pin)
//   TX del GPS  ->  GPIO18 (RX1 del ESP32-S3)
//   RX del GPS  ->  GPIO17 (TX1 del ESP32-S3)
#define PIN_GPS_RX 18
#define PIN_GPS_TX 17
#define GPS_UART   1
#define GPS_BAUD   9600     // velocidad de fábrica del NEO-6M

// LED RGB integrado (WS2812). En la mayoría de placas N16R8 es GPIO48;
// en algunas versiones (v1.1) es GPIO38. Si no enciende, prueba 38.
#define PIN_RGB 48
#define RGB_BRILLO 20       // 0-255; bajo para no deslumbrar

#include <Arduino.h>
// Enciende el LED RGB en verde (true) o lo apaga (false)
inline void ledEstado(bool encendido) {
  if (encendido) neopixelWrite(PIN_RGB, 0, RGB_BRILLO, 0);
  else           neopixelWrite(PIN_RGB, 0, 0, 0);
}
// Color libre (r, g, b de 0 a 255)
inline void ledColor(uint8_t r, uint8_t g, uint8_t b) {
  neopixelWrite(PIN_RGB, r, g, b);
}

// ---------------------------------------------------------------------------
//  Velocidades
// ---------------------------------------------------------------------------
#define SERIAL_BAUD 115200  // monitor serie y visualizador en Python
#define IMU_HZ      50      // frecuencia de muestreo del IMU (Hz)

// ---------------------------------------------------------------------------
//  Calibración del IMU
//  Ejecuta la práctica 3 con el sensor quieto y copia aquí los valores
//  que imprime. Con 0.0 el programa funciona, pero con más error.
// ---------------------------------------------------------------------------
#define GYRO_BIAS_X 0.0f    // °/s
#define GYRO_BIAS_Y 0.0f    // °/s
#define GYRO_BIAS_Z 0.0f    // °/s
#define ACC_OFFSET_X 0.0f   // m/s²
#define ACC_OFFSET_Y 0.0f   // m/s²
#define ACC_OFFSET_Z 0.0f   // m/s²

// ---------------------------------------------------------------------------
//  Constantes físicas
// ---------------------------------------------------------------------------
#define GRAVEDAD 9.80665f              // m/s²
#define PRESION_NIVEL_MAR_HPA 1013.25f // atmósfera estándar
