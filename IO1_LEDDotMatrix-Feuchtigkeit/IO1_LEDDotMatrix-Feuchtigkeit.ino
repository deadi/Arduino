#include <LedControl.h>
#include "dht_nonblocking.h"

#define DHT_SENSOR_TYPE DHT_TYPE_11

static const int DHT_SENSOR_PIN = 2;
const int DIN_PIN = 51;
const int CLK_PIN = 52;
const int CS_PIN = 53;
const int NUM_DEVICES = 4;  // 1 bei einzelnem 8x8-Modul

const float RH_MIN = 40.0;  // unterste Reihe
const float RH_MAX = 80.0;  // oberste Reihe
const int ROWS = 8;

DHT_nonblocking dht_sensor(DHT_SENSOR_PIN, DHT_SENSOR_TYPE);
LedControl lc = LedControl(DIN_PIN, CLK_PIN, CS_PIN, NUM_DEVICES);

void setup() {
  Serial.begin(9600);
  delay(200);  // MAX7219 hochfahren lassen
  for (int d = 0; d < NUM_DEVICES; d++) {
    lc.shutdown(d, false);
    lc.setIntensity(d, 2);
    lc.clearDisplay(d);
  }
}

static bool measure_environment(float *temperature, float *humidity) {
  static unsigned long measurement_timestamp = millis();

  if (millis() - measurement_timestamp > 3000ul) {
    if (dht_sensor.measure(temperature, humidity) == true) {
      measurement_timestamp = millis();
      return true;
    }
  }
  return false;
}

int humidity_to_row(float humidity) {
  float step = (RH_MAX - RH_MIN) / (ROWS - 1);  // 40 / 7 = 5.71 %
  int row = (int)((humidity - RH_MIN) / step + 0.5);
  return constrain(row, 0, ROWS - 1);
}

void show_line(int row) {
  for (int d = 0; d < NUM_DEVICES; d++) {
    lc.clearDisplay(d);
    lc.setRow(d, row, 0xFF);
  }
}

void loop() {
  float temperature;
  float humidity;

  if (measure_environment(&temperature, &humidity) == true) {
    int row = humidity_to_row(humidity);
    show_line(row);

    Serial.print("H = ");
    Serial.print(humidity, 1);
    Serial.print("%, Reihe ");
    Serial.println(row);
  }
}
