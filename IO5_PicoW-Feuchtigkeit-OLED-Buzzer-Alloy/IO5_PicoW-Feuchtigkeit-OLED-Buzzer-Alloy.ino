// IO5: alles auf dem Pico W ohne Mega
// Kapazitiver Bodenfeuchtesensor (analog) -> OLED, Buzzer-Melodie, Senden an Grafana Alloy
// Taster 1 (GP14): OLED ein/aus, Taster 2 (GP15): Buzzer ON/OFF
// Board: Raspberry Pi Pico W (Arduino-Pico Core von Earle Philhower)
// Autor: claude-sonnet-5-5
#include <WiFi.h>
#include <HTTPClient.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1327.h>
#include "melodie.h"
#include "secrets.h"  // WIFI_SSID, WIFI_PASS, ALLOY_URL (siehe secrets.h.example)

const int SOIL_HUMIDITY_PIN = 26;  // GP26 = A0, Pin 31: analoger Ausgang des Bodenfeuchtesensors
const int BUZZER_PIN = 9;  // ueber 1 kOhm an die Basis von Q1
const int BUTTON_OLED_PIN = 14;    // gegen GND, INPUT_PULLUP
const int BUTTON_BUZZER_PIN = 15;  // gegen GND, INPUT_PULLUP
const uint8_t OLED_ADDR = 0x3D;    // A0-Jumper offen. Gebrueckt: 0x3C

// Kalibrierung, 12 Bit (0 bis 4095), mit angestecktem GND gemessen.
//   trocken (Luft): 2750
//   nass (Wasser bis zur Markierung): 1297 bis 1300  ->  1298
// Bei diesem Sensor SINKT der Rohwert mit der Naesse. Die Formel in raw_to_percent() rechnet
// in beide Richtungen richtig.
const int SOIL_DRY_RAW = 2750;
const int SOIL_WET_RAW = 1298;
const int SOIL_SAMPLES = 16;                  // Mittelwert gegen Rauschen
const unsigned long SOIL_INTERVAL_MS = 1000;

const float MOISTURE_DRY_ALARM_PCT = 25.0;  // Melodie, wenn die Bodenfeuchte DARUNTER faellt (zu trocken)
const float MOISTURE_HYSTERESIS_PCT = 5.0;  // erst darueber (30 %) wieder scharf
const unsigned long SEND_INTERVAL_MS = 10000;
const unsigned long DEBOUNCE_MS = 50;

// --- Prototyp, noch nicht verwendet: HC-SR04 und Licht in Home Assistant (Ausbaustufe) ---
const int TRIG_PIN = 6;                       // GP6, Pin 9
const int ECHO_PIN = 7;                       // GP7, Pin 10, ueber Teiler 1 kOhm / 2 kOhm (5 V -> 3.3 V)
const int TRIGGER_DISTANCE_CM = 50;           // darunter gilt als Annaeherung
const unsigned long LIGHT_ON_MS = 60UL * 1000UL;  // Testintervall 1 min
// Echtbetrieb: const unsigned long LIGHT_ON_MS = 30UL * 60UL * 1000UL;  // 30 min
bool light_on = false;                        // Licht wurde eingeschaltet
unsigned long light_on_since = 0;             // millis() beim Einschalten
// ------------------------------------------------------------------------------------

Adafruit_SSD1327 display(128, 128, &Wire, -1, 1000000);

int soil_raw = -1;       // -1 = noch keine Messung
float moisture = NAN;    // Bodenfeuchte in Prozent
bool buzzer_enabled = true;
bool moisture_alarm = false;
bool oled_on = false;
bool redraw = true;
int last_http = 0;  // 0 = noch nichts gesendet, 204 = Erfolg, <0 = Fehler

// Hardware-Entprellung mit Kondensator (OPTIONAL, die Software unten entprellt schon mit 50 ms)
//
// Warum es sie NICHT braucht, auch keinen externen Widerstand:
//   - Der Pin hat einen eingebauten Pull-up (50 ... 80 kOhm), INPUT_PULLUP schaltet ihn ein.
//   - Das Prellen faengt die Software ab: ein Wechsel zaehlt erst nach 50 ms stabilem Signal.
//   - Der Eingang hat einen Schmitt-Trigger (Hysterese 0.2 V), der Pin ist nur Eingang.
//   Ein Kondensator wuerde das nur doppeln. Sinnvoll erst bei langen Leitungen oder Stoerungen.
//
// Daten (RP2040-Datenblatt, Tabelle GPIO, bei IOVDD = 3.3 V):
//   interner Pull-up RPU = 50 ... 80 kOhm, VIH (High ab) = 2.0 V, VIL (Low bis) = 0.8 V
// Schaltung: Taster (Schliesser) von GPIO nach GND, dazu 100 nF parallel (Pin gegen GND),
//   in Reihe zum Taster 1 kOhm. Ein externer Pull-up ist nicht noetig (der interne genuegt).
//
// Loslassen: C laedt sich ueber RPU von 0 V auf, bis der Pin VIH erreicht:
//   t = RPU * C * ln(3.3 / (3.3 - 2.0)) = 0.93 * RPU * C
// Ziel: t >= 5 ms (angenommene Prellzeit eines Tasters, nicht gemessen), gerechnet mit dem
//   kleinsten Pull-up (schnellster Fall, RPU = 50 kOhm):
//   C >= 5 ms / (0.93 * 50 kOhm) = 107 nF  ->  gewaehlt 100 nF (Aufdruck "104")
//   Kontrolle: t = 0.93 * 50 kOhm * 100 nF = 4.7 ms  ...  0.93 * 80 kOhm * 100 nF = 7.4 ms
//
// Druecken: C entlaedt sich ueber die 1 kOhm: tau = 1 kOhm * 100 nF = 100 us (viel kuerzer
//   als das Prellen). Der Entladestrom ist auf 3.3 V / 1 kOhm = 3.3 mA begrenzt.
// Pegel bei gedrueckt: 3.3 V * 1 kOhm / (1 kOhm + 50 kOhm) = 0.065 V, also unter VIL (0.8 V).
//   Der Reihenwiderstand darf hoechstens ca. 16 kOhm haben (0.8 V / 3.3 V = 0.24).
//
// Das Loslassen wird so um 5 bis 7 ms verzoegert. Gegen die 50 ms der Software ist das klein.

struct Button {
  int pin;
  bool last_raw;
  bool stable;
  unsigned long changed_at;
};

Button button_oled = {BUTTON_OLED_PIN, HIGH, HIGH, 0};
Button button_buzzer = {BUTTON_BUZZER_PIN, HIGH, HIGH, 0};

// true genau einmal beim Druecken (entprellt)
bool button_pressed(Button &b) {
  bool raw = digitalRead(b.pin);
  if (raw != b.last_raw) {
    b.last_raw = raw;
    b.changed_at = millis();
  }
  if (millis() - b.changed_at >= DEBOUNCE_MS && raw != b.stable) {
    b.stable = raw;
    return b.stable == LOW;
  }
  return false;
}

// Rohwert des Sensors: Mittelwert aus mehreren Messungen (12 Bit)
int read_soil_raw() {
  long sum = 0;
  for (int i = 0; i < SOIL_SAMPLES; i++) {
    sum += analogRead(SOIL_HUMIDITY_PIN);
  }
  return sum / SOIL_SAMPLES;
}

// Rohwert in Prozent umrechnen: SOIL_DRY_RAW = 0 %, SOIL_WET_RAW = 100 %
float raw_to_percent(int raw) {
  float pct = (SOIL_DRY_RAW - raw) * 100.0 / (SOIL_DRY_RAW - SOIL_WET_RAW);
  return constrain(pct, 0.0, 100.0);
}

// Melodie ohne delay(): jede Note wird in loop() weitergeschaltet
bool melody_playing = false;
int melody_index = 0;
unsigned long melody_next_at = 0;

void melody_start() {
  melody_playing = true;
  melody_index = 0;
  melody_next_at = millis();
}

void melody_stop() {
  melody_playing = false;
  noTone(BUZZER_PIN);
}

void melody_update() {
  if (!melody_playing || millis() < melody_next_at) {
    return;
  }
  if (melody_index >= MELODIE_LENGTH) {
    melody_stop();
    return;
  }
  int duration = 1000 / melodieTempo[melody_index];
  if (melodie[melody_index] != NOTE_REST) {
    tone(BUZZER_PIN, melodie[melody_index], duration);
  }
  melody_next_at = millis() + duration * 1.3;  // Pause zwischen den Noten
  melody_index++;
}

void oled_set(bool on) {
  oled_on = on;
  display.oled_command(on ? SSD1327_DISPLAYON : SSD1327_DISPLAYOFF);
  redraw = true;
}

void draw_oled() {
  display.clearDisplay();
  display.setTextColor(SSD1327_WHITE);

  display.setTextSize(2);
  display.setCursor(4, 8);
  display.print("Boden ");
  if (isnan(moisture)) {
    display.print("--");
  } else {
    display.print(moisture, 0);
    display.print("%");
  }

  display.setCursor(4, 34);
  display.print("Roh ");
  if (soil_raw < 0) {
    display.print("--");
  } else {
    display.print(soil_raw);
  }

  display.setCursor(4, 60);
  display.print("Buzzer ");
  display.print(buzzer_enabled ? "ON" : "OFF");

  display.setTextSize(1);
  display.setCursor(4, 92);
  display.print("WLAN ");
  display.print(WiFi.status() == WL_CONNECTED ? "ok" : "--");
  display.setCursor(4, 106);
  display.print("Alloy ");
  if (last_http == 0) {
    display.print("--");
  } else {
    display.print(last_http);
  }
  display.display();
}

// Messwerte als Textzeile an Alloy (HTTP POST, Erfolg: 204)
void send_to_alloy() {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("WLAN nicht verbunden, kein Senden");
    return;
  }
  if (isnan(moisture)) {
    return;
  }
  String line = "moisture=" + String(moisture, 1) + " raw=" + String(soil_raw)
                + " buzzer=" + String(buzzer_enabled ? 1 : 0);
  HTTPClient http;
  http.setTimeout(2000);  // blockiert hoechstens 2 s
  if (http.begin(ALLOY_URL)) {
    http.addHeader("Content-Type", "text/plain");
    last_http = http.POST(line);
    Serial.println(line + " -> HTTP " + String(last_http) + " (" + HTTPClient::errorToString(last_http)
                   + "), Pico-IP " + WiFi.localIP().toString());
    http.end();
    redraw = true;
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(BUTTON_OLED_PIN, INPUT_PULLUP);
  pinMode(BUTTON_BUZZER_PIN, INPUT_PULLUP);

  Wire.setSDA(4);  // GP4, Pin 6
  Wire.setSCL(5);  // GP5, Pin 7

  analogReadResolution(12);  // Standard waeren 10 Bit

  delay(500);  // OLED nach dem Einstecken anlaufen lassen (wie im erfolgreichen Smoke Test)
  while (!display.begin(OLED_ADDR)) {  // wiederholen statt haengen bleiben
    Serial.println("OLED nicht gefunden: Verdrahtung und Adresse pruefen");
    delay(1000);
  }
  Serial.println("OLED gefunden");
  oled_set(false);  // Display startet aus, Taster 1 schaltet es ein

  WiFi.beginNoBlock(WIFI_SSID, WIFI_PASS);  // begin() wuerde bis zur Verbindung blockieren
}

void loop() {
  static unsigned long soil_timestamp = 0;
  static unsigned long send_timestamp = 0;
  static unsigned long draw_timestamp = 0;

  if (millis() - soil_timestamp >= SOIL_INTERVAL_MS) {
    soil_timestamp = millis();
    soil_raw = read_soil_raw();
    moisture = raw_to_percent(soil_raw);
    redraw = true;

    if (!moisture_alarm && moisture < MOISTURE_DRY_ALARM_PCT) {
      moisture_alarm = true;
      if (buzzer_enabled) {
        melody_start();  // einmal beim Unterschreiten (zu trocken, giessen)
      }
    } else if (moisture_alarm && moisture > MOISTURE_DRY_ALARM_PCT + MOISTURE_HYSTERESIS_PCT) {
      moisture_alarm = false;
    }
    Serial.print("Roh = ");
    Serial.print(soil_raw);
    Serial.print(", Boden = ");
    Serial.print(moisture, 1);
    Serial.println("%");
  }

  // Buzzer-Test ohne Feuchte: im Seriellen Monitor "t" senden (Zeilenende egal)
  while (Serial.available()) {
    if (Serial.read() == 't') {
      if (buzzer_enabled) {
        Serial.println("Test: Melodie");
        melody_start();
      } else {
        Serial.println("Test: Buzzer ist OFF (Taster 2)");
      }
    }
  }

  if (button_pressed(button_oled)) {
    oled_set(!oled_on);
    Serial.println(oled_on ? "OLED ein" : "OLED aus");
  }

  if (button_pressed(button_buzzer)) {
    buzzer_enabled = !buzzer_enabled;
    if (!buzzer_enabled) {
      melody_stop();
    }
    redraw = true;
    Serial.println(buzzer_enabled ? "Buzzer ON" : "Buzzer OFF");
  }

  melody_update();

  if (millis() - send_timestamp >= SEND_INTERVAL_MS) {
    send_timestamp = millis();
    send_to_alloy();
  }

  if (oled_on && (redraw || millis() - draw_timestamp >= 1000)) {
    draw_timestamp = millis();
    redraw = false;
    draw_oled();
  }
}
