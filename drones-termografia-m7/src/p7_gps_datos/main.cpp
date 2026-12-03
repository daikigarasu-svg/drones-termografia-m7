// =============================================================================
//  Práctica 7 · GPS: posición, satélites y precisión
//
//  Qué hace: interpreta las frases NMEA con la librería TinyGPSPlus y muestra
//  una vez por segundo: estado del fix, satélites, HDOP, latitud, longitud,
//  altitud, velocidad, rumbo y la distancia al "punto de despegue" (el
//  primer fix válido).
//
//  Experimentos:
//    1. Arranque en frío: anota cuántos segundos tarda el primer fix.
//    2. Deja el GPS quieto 5 minutos: ¿cuánto se "mueve" la posición?
//       (dist_home debería ser 0, pero oscila unos metros: eso es el error).
//    3. Compara HDOP junto a una pared o bajo un árbol vs. a cielo abierto.
//    4. Camina 50 m: compara dist_home con una cinta métrica o Google Maps.
//    5. Compara la altitud del GPS con la del barómetro (práctica 5).
// =============================================================================
#include <Arduino.h>
#include <TinyGPSPlus.h>
#include "config.h"

HardwareSerial gpsSerial(GPS_UART);  // UART1 del ESP32-S3
TinyGPSPlus gps;

bool hayHome = false;
double homeLat = 0, homeLon = 0;
uint32_t tArranque = 0, tPrimerFix = 0;

void imprimirEstado() {
  Serial.println("--------------------------------------------------");
  uint32_t seg = (millis() - tArranque) / 1000;

  if (gps.charsProcessed() < 10) {
    Serial.printf("[%lus] No llegan datos del GPS: revisa el cableado.\n", (unsigned long)seg);
    return;
  }

  Serial.printf("[%lus] Satelites: %lu   HDOP: %.1f   Frases validas: %lu   Con error: %lu\n",
                (unsigned long)seg,
                gps.satellites.isValid() ? (unsigned long)gps.satellites.value() : 0UL,
                gps.hdop.isValid() ? gps.hdop.hdop() : 99.9,
                (unsigned long)gps.passedChecksum(), (unsigned long)gps.failedChecksum());

  if (!gps.location.isValid() || gps.location.age() > 2000) {
    Serial.println("Sin fix todavia. Sal a cielo abierto y espera (arranque en frio: 30 s a varios min).");
    return;
  }

  if (!hayHome) {
    hayHome = true;
    homeLat = gps.location.lat();
    homeLon = gps.location.lng();
    tPrimerFix = seg;
    Serial.printf(">>> Primer fix en %lu s. Punto de despegue guardado.\n", (unsigned long)tPrimerFix);
  }

  double dist = TinyGPSPlus::distanceBetween(gps.location.lat(), gps.location.lng(), homeLat, homeLon);
  double rumboHome = TinyGPSPlus::courseTo(gps.location.lat(), gps.location.lng(), homeLat, homeLon);

  Serial.printf("Lat: %.6f   Lon: %.6f   Alt: %.1f m\n",
                gps.location.lat(), gps.location.lng(),
                gps.altitude.isValid() ? gps.altitude.meters() : NAN);
  Serial.printf("Velocidad: %.1f km/h   Rumbo: %.0f grados (%s)\n",
                gps.speed.kmph(), gps.course.deg(),
                TinyGPSPlus::cardinal(gps.course.deg()));
  Serial.printf("Distancia al despegue: %.1f m   Rumbo al despegue: %.0f grados\n", dist, rumboHome);
  if (gps.time.isValid()) {
    Serial.printf("Hora UTC: %02d:%02d:%02d   Antiguedad del dato: %lu ms\n",
                  gps.time.hour(), gps.time.minute(), gps.time.second(),
                  (unsigned long)gps.location.age());
  }
  // Precisión horizontal aproximada: HDOP x precisión del receptor (~2.5 m en el NEO-6M)
  if (gps.hdop.isValid()) {
    Serial.printf("Error horizontal aproximado: %.1f m\n", gps.hdop.hdop() * 2.5);
  }
}

void setup() {
  Serial.begin(SERIAL_BAUD);
  delay(1500);
  gpsSerial.begin(GPS_BAUD, SERIAL_8N1, PIN_GPS_RX, PIN_GPS_TX);
  tArranque = millis();
  Serial.println("=== Practica 7 - Datos del GPS ===");
}

void loop() {
  while (gpsSerial.available()) gps.encode(gpsSerial.read());

  static uint32_t siguiente = 0;
  if (millis() >= siguiente) {
    siguiente = millis() + 1000;
    imprimirEstado();
  }
}
