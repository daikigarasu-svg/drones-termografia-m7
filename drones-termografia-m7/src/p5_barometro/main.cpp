// =============================================================================
//  Práctica 5 · Barómetro BMP280: presión y altitud relativa
//
//  Idea clave: el barómetro no mide altura, mide presión. La presión baja
//  unos 12 Pa (0.12 hPa) por cada metro que subes cerca del nivel del mar.
//  Para un dron importa la altitud RELATIVA al punto de despegue, así que
//  al arrancar tomamos la presión de referencia p0.
//
//      h = 44330 · (1 − (p / p0)^(1/5.255))      [m]
//
//  Experimentos:
//    1. Deja el sensor quieto: ¿cuánto "brinca" alt_rel? Ese es el ruido.
//    2. Súbelo de la mesa al techo (o sube un piso): ¿coincide la altura?
//    3. Sopla cerca del sensor o pásale un ventilador: el aire en movimiento
//       cambia la presión. Por eso en los drones se cubre con espuma.
//    4. Déjalo 10 minutos: la presión atmosférica cambia y la altura "deriva".
//
//  Visualiza:  python graficar_serie.py --puerto COM3 --columnas alt_rel alt_filtrada
// =============================================================================
#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_BMP280.h>
#include "config.h"

Adafruit_BMP280 baro(&Wire);
float p0 = PRESION_NIVEL_MAR_HPA;  // presión de referencia (despegue), hPa
float altFiltrada = 0;
const float BETA = 0.10f;          // filtro exponencial: 0.1 = suave

float altitudRelativa(float p_hPa) {
  return 44330.0f * (1.0f - powf(p_hPa / p0, 1.0f / 5.255f));
}

bool iniciarBarometro() {
  // La mayoría de los módulos usan 0x76; los tipo Adafruit, 0x77
  if (baro.begin(0x76)) return true;
  if (baro.begin(0x77)) return true;
  return false;
}

void setup() {
  Serial.begin(SERIAL_BAUD);
  delay(1500);
  Wire.begin(PIN_SDA, PIN_SCL, I2C_HZ);
  if (!iniciarBarometro()) {
    Serial.println("# ERROR: no se encontro el BMP280. Ejecuta la practica 1.");
    while (true) delay(1000);
  }
  // Configuración recomendada por Bosch para "navegación en interiores":
  // máxima resolución de presión y filtro IIR interno
  baro.setSampling(Adafruit_BMP280::MODE_NORMAL,
                   Adafruit_BMP280::SAMPLING_X2,    // temperatura
                   Adafruit_BMP280::SAMPLING_X16,   // presión
                   Adafruit_BMP280::FILTER_X16,
                   Adafruit_BMP280::STANDBY_MS_1);

  // Presión de referencia = promedio de 50 lecturas en el punto de despegue
  delay(200);
  double suma = 0;
  for (int i = 0; i < 50; i++) {
    suma += baro.readPressure() / 100.0;  // Pa -> hPa
    delay(20);
  }
  p0 = suma / 50.0;

  Serial.printf("# Practica 5 - Barometro. Presion de referencia p0 = %.2f hPa\n", p0);
  Serial.printf("# Altitud estimada sobre el nivel del mar (atm. estandar): %.0f m\n",
                baro.readAltitude(PRESION_NIVEL_MAR_HPA));
  Serial.println("# t_ms,presion_hPa,temp_C,alt_rel,alt_filtrada");
}

void loop() {
  static uint32_t siguiente = 0;
  if (millis() < siguiente) return;
  siguiente = millis() + 40;   // 25 Hz

  float p = baro.readPressure() / 100.0f;  // hPa
  float t = baro.readTemperature();
  float h = altitudRelativa(p);
  altFiltrada = BETA * h + (1.0f - BETA) * altFiltrada;

  Serial.printf("%lu,%.3f,%.2f,%.2f,%.2f\n", (unsigned long)millis(), p, t, h, altFiltrada);
}
