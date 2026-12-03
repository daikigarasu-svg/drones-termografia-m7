// =============================================================================
//  Práctica 6 · GPS: tramas NMEA crudas
//
//  Qué hace: todo lo que envía el NEO-6M por su TX se reenvía tal cual al
//  monitor serie. Así ves el "idioma" del GPS: frases NMEA de texto.
//
//  Frases más importantes:
//    $GPGGA  posición, altitud, número de satélites, HDOP, calidad del fix
//    $GPRMC  posición, velocidad, rumbo, fecha y hora UTC
//    $GPGSV  satélites a la vista y su intensidad de señal (SNR)
//    $GPGSA  satélites usados y DOP
//
//  Qué esperar:
//    - Sin fix: campos vacíos ",,,," y en GGA calidad = 0.
//    - Con fix (al aire libre, 30 s a varios minutos en arranque en frío):
//      el LED del módulo parpadea y GGA muestra calidad 1.
//
//  Si no aparece NADA: TX y RX están invertidos o falta GND común.
// =============================================================================
#include <Arduino.h>
#include "config.h"

HardwareSerial gpsSerial(GPS_UART);  // UART1 del ESP32-S3

void setup() {
  Serial.begin(SERIAL_BAUD);
  delay(1500);
  gpsSerial.begin(GPS_BAUD, SERIAL_8N1, PIN_GPS_RX, PIN_GPS_TX);
  ledEstado(false);
  Serial.println("=== Practica 6 - Tramas NMEA del GPS ===");
  Serial.printf("GPS en RX=GPIO%d, TX=GPIO%d a %d baudios\n", PIN_GPS_RX, PIN_GPS_TX, GPS_BAUD);
}

void loop() {
  static uint32_t ultimoDato = 0, ultimoAviso = 0;

  while (gpsSerial.available()) {
    char c = gpsSerial.read();
    Serial.write(c);
    ultimoDato = millis();
  }
  ledEstado((millis() - ultimoDato) < 100);  // el LED RGB parpadea con los datos

  // Aviso si el GPS no envía nada
  if (millis() - ultimoDato > 5000 && millis() - ultimoAviso > 5000) {
    Serial.println("[aviso] No llegan datos del GPS: revisa TX del GPS->GPIO18, RX del GPS->GPIO17, VCC y GND.");
    ultimoAviso = millis();
  }
}
