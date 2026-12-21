#include <LedControl.h>
#include "dht_nonblocking.h"
#include "melodie.h"

#define DHT_SENSOR_TYPE DHT_TYPE_11

static const int DHT_SENSOR_PIN = 2;
const int TRIG_PIN = 7;
const int ECHO_PIN = 8;
const int BUZZER_PIN = 9;  // ueber 1 kOhm an die Basis von Q1
const int DIN_PIN = 51;
const int CLK_PIN = 52;
const int CS_PIN = 53;
const int NUM_DEVICES = 1;  // 1 bei einzelnem 8x8-Modul

const float RH_MIN = 40.0;  // unterste Reihe
const float RH_MAX = 80.0;  // oberste Reihe
const int ROWS = 8;

const int START_CM = 100;  // darunter startet der Night Rider
const int STEP_CM = 20;    // pro STEP_cm eine Spalte mehr je Seite
const int COLS = 8 * NUM_DEVICES;
const int HALF = COLS / 2;  // Spalten je Seite der Mitte
const unsigned long DISTANCE_INTERVAL_MS = 100;  // Datenblatt: ueber 60 ms
const float HUMIDITY_ALARM_PCT = 80.0;       // Melodie beim Ueberschreiten
const float HUMIDITY_HYSTERESIS_PCT = 5.0;   // erst darunter wieder scharf
const unsigned long STATUS_INTERVAL_MS = 500;    // Statuszeile an den Pico

DHT_nonblocking dht_sensor(DHT_SENSOR_PIN, DHT_SENSOR_TYPE);
LedControl lc = LedControl(DIN_PIN, CLK_PIN, CS_PIN, NUM_DEVICES);

int humidity_row = -1;  // -1 = noch keine Feuchte gemessen, keine Linie
int bar_level = 0;      // 0 = aus, 1..HALF = Spalten je Seite
float last_humidity = -1;  // -1 = noch keine Feuchte gemessen
bool buzzer_enabled = true;  // Taster 2 am Pico schaltet um
bool humidity_alarm = false;  // Feuchte liegt ueber der Schwelle

void setup() {
  Serial.begin(9600);
  Serial1.begin(9600);  // TX1 = D18, RX1 = D19 (ueber Pegelwandler zum Pico)
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  pinMode(BUZZER_PIN, OUTPUT);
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

int distance_to_level() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  long us = pulseIn(ECHO_PIN, HIGH, 30000);
  float cm = us * 0.034 / 2;

  if (us == 0 || cm >= START_CM) {
    return 0;
  }
  int steps = (int)((START_CM - cm) / STEP_CM) + 1;
  return constrain(steps, 1, HALF);
}

byte bar_mask(int device, int level) {
  byte mask = 0;
  for (int c = 0; c < 8; c++) {
    int col = 8 * device + c;  // 0..COLS-1, Mitte zwischen HALF-1 und HALF
    if (col >= HALF - level && col < HALF + level) {
      mask |= 0x80 >> c;
    }
  }
  return mask;
}

void draw(int line_row, int level) {
  for (int d = 0; d < NUM_DEVICES; d++) {
    byte mask = bar_mask(d, level);
    for (int r = 0; r < ROWS; r++) {
      // Feuchte-Linie invertiert den Balken, so bleibt sie immer sichtbar
      byte value = (r == line_row) ? (mask ^ 0xFF) : mask;
      lc.setRow(d, r, value);
    }
  }
}

// Befehle vom Pico: eine Textzeile pro Befehl, z. B. "TOGGLE"
void read_commands() {
  static char line[16];
  static int length = 0;

  while (Serial1.available()) {
    char c = Serial1.read();
    if (c == '\n') {
      line[length] = '\0';
      if (strcmp(line, "TOGGLE") == 0) {
        buzzer_enabled = !buzzer_enabled;
        if (!buzzer_enabled) {
          noTone(BUZZER_PIN);
        }
        Serial.print("Buzzer ");
        Serial.println(buzzer_enabled ? "ON" : "OFF");
      }
      length = 0;
    } else if (c != '\r' && length < (int)sizeof(line) - 1) {
      line[length++] = c;
    }
  }
}

// Status an den Pico: "H=63.0,L=3,B=1" (H=-1: noch keine Feuchte)
void send_status() {
  Serial1.print("H=");
  Serial1.print(last_humidity, 1);
  Serial1.print(",L=");
  Serial1.print(bar_level);
  Serial1.print(",B=");
  Serial1.println(buzzer_enabled ? 1 : 0);
}

void loop() {
  float temperature;
  float humidity;
  bool changed = false;
  bool humidity_exceeded = false;  // nur beim Ueberschreiten wahr

  if (measure_environment(&temperature, &humidity) == true) {
    humidity_row = humidity_to_row(humidity);
    last_humidity = humidity;
    changed = true;

    if (!humidity_alarm && humidity > HUMIDITY_ALARM_PCT) {
      humidity_alarm = true;
      humidity_exceeded = true;
    } else if (humidity_alarm && humidity < HUMIDITY_ALARM_PCT - HUMIDITY_HYSTERESIS_PCT) {
      humidity_alarm = false;
    }

    Serial.print("H = ");
    Serial.print(humidity, 1);
    Serial.print("%, Reihe ");
    Serial.println(humidity_row);
  }

  static unsigned long distance_timestamp = 0;
  if (millis() - distance_timestamp >= DISTANCE_INTERVAL_MS) {
    distance_timestamp = millis();
    int new_level = distance_to_level();

    if (new_level != bar_level) {
      bar_level = new_level;
      changed = true;

      Serial.print("Stufe ");
      Serial.println(bar_level);
    }
  }

  if (changed) {
    draw(humidity_row, bar_level);
  }

  // Feuchte ueber der Schwelle: Melodie einmal spielen
  if (buzzer_enabled && humidity_exceeded) {
    playMelodie(BUZZER_PIN);  // blockiert ca. 1.7 s
  }

  read_commands();

  static unsigned long status_timestamp = 0;
  if (millis() - status_timestamp >= STATUS_INTERVAL_MS) {
    status_timestamp = millis();
    send_status();
  }
}
