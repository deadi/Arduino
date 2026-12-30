// IO6: Bodenfeuchte als Zeiger (Servo) und auf dem LCD1602
// Kapazitiver Bodenfeuchtesensor v1.2 (analog) -> Hebel 0 bis 180 Grad im Uhrzeigersinn, LCD
// Taster: schaltet zwischen SENSOR (Standard) und POTI (simulierte Feuchte) um
// Board: Arduino Mega 2560
// Autor: claude-opus-5-6
#include <LiquidCrystal.h>
#include <Servo.h>

// Pins wie auf dem geloeteten Shield (30.12.2026)
const int SOIL_HUMIDITY_PIN = A8;  // AOUT des Bodenfeuchtesensors
const int POTI_PIN = A1;           // Schleifer des Simulations-Potis
const int BUTTON_MODE_PIN = 10;    // gegen GND, INPUT_PULLUP
const int SERVO_PIN = 4;

LiquidCrystal lcd(35, 31, 23, 27, 45, 49);  // RS, E, D4, D5, D6, D7
Servo servo;

// Kalibrierung, 10 Bit (0 bis 1023), am 30.12.2026 am eigenen Sensor (v1.2) gemessen.
// Rohwert steht auf dem LCD: Sensor in Luft -> SOIL_DRY_RAW, in Wasser bis zur Markierung
// -> SOIL_WET_RAW. Der Rohwert SINKT mit der Naesse.
const int SOIL_DRY_RAW = 459;  // 0 %
const int SOIL_WET_RAW = 214;  // 100 %

const int SAMPLES = 16;                          // Mittelwert gegen Rauschen
const unsigned long MEASURE_INTERVAL_MS = 100;
const unsigned long LCD_INTERVAL_MS = 200;
const unsigned long DEBOUNCE_MS = 50;
const int DEADBAND_PCT = 2;                      // kleinere Aenderungen ignorieren (Zittern)
const unsigned long SERVO_STEP_MS = 15;          // 1 Grad pro Schritt, schont die 5 V des Mega

// Endanschlaege des Servos in Mikrosekunden. Brummt er am Anschlag, Bereich verkleinern.
const int SERVO_MIN_US = 544;
const int SERVO_MAX_US = 2400;

// Der Hebel soll im Uhrzeigersinn von 0 % nach 100 % laufen (Blick auf die Achse).
// Uebliche Modellbau-Servos drehen mit steigendem Winkel GEGEN den Uhrzeigersinn, darum
// umgekehrt. Der Servo in Wokwi dreht im Uhrzeigersinn (Build mit -DWOKWI, siehe README).
#ifdef WOKWI
const bool SERVO_REVERSED = false;
#else
const bool SERVO_REVERSED = true;  // laeuft der Hebel falsch herum: false
#endif

bool poti_mode = false;  // false = SENSOR (Standard), true = POTI
int raw_value = 0;       // Rohwert der aktiven Quelle
int moisture = -1;       // Feuchte in Prozent, -1 = noch keine Messung
int lever_angle = 0;     // aktuelle Hebelstellung, 0 = 0 %, 180 = 100 %

struct Button {
  int pin;
  bool last_raw;
  bool stable;
  unsigned long changed_at;
};

Button button_mode = {BUTTON_MODE_PIN, HIGH, HIGH, 0};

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

int read_average(int pin) {
  analogRead(pin);  // erste Messung nach dem Kanalwechsel verwerfen
  long sum = 0;
  for (int i = 0; i < SAMPLES; i++) {
    sum += analogRead(pin);
  }
  return sum / SAMPLES;
}

// Aktive Quelle lesen und in Prozent umrechnen
void measure() {
  int percent;
  if (poti_mode) {
    raw_value = read_average(POTI_PIN);
    percent = map(raw_value, 0, 1023, 0, 100);
  } else {
    raw_value = read_average(SOIL_HUMIDITY_PIN);
    percent = map(raw_value, SOIL_DRY_RAW, SOIL_WET_RAW, 0, 100);
  }
  percent = constrain(percent, 0, 100);

  // 0 % und 100 % immer uebernehmen, sonst erreicht der Hebel die Enden nicht
  if (moisture < 0 || abs(percent - moisture) >= DEADBAND_PCT || percent == 0 || percent == 100) {
    moisture = percent;
  }
}

void write_lever(int angle) {
  int servo_angle = SERVO_REVERSED ? 180 - angle : angle;
  servo.writeMicroseconds(map(servo_angle, 0, 180, SERVO_MIN_US, SERVO_MAX_US));
}

// Hebel um hoechstens 1 Grad Richtung Zielwinkel bewegen
void step_lever() {
  int target = map(moisture, 0, 100, 0, 180);
  if (lever_angle == target) return;
  lever_angle += (target > lever_angle) ? 1 : -1;
  write_lever(lever_angle);
}

// Zahl rechtsbuendig, damit keine alten Ziffern stehen bleiben
void print_padded(int value, int width) {
  String text(value);
  for (int i = text.length(); i < width; i++) {
    lcd.print(' ');
  }
  lcd.print(text);
}

// Zeile 1: "SENSOR      63 %"   Zeile 2: "Roh  356    113°"
void draw_lcd() {
  lcd.setCursor(0, 0);
  lcd.print(poti_mode ? "POTI       " : "SENSOR     ");
  print_padded(moisture, 3);
  lcd.print(" %");
  lcd.setCursor(0, 1);
  lcd.print("Roh ");
  print_padded(raw_value, 4);
  lcd.print("    ");
  print_padded(lever_angle, 3);
  lcd.write((uint8_t)223);  // Gradzeichen im Zeichensatz des LCD
}

void setup() {
  Serial.begin(9600);
  pinMode(BUTTON_MODE_PIN, INPUT_PULLUP);
  lcd.begin(16, 2);
  write_lever(lever_angle);  // Startstellung setzen, bevor der Servo Impulse bekommt
  servo.attach(SERVO_PIN, SERVO_MIN_US, SERVO_MAX_US);
  measure();
  draw_lcd();
}

void loop() {
  static unsigned long measured_at = 0;
  static unsigned long stepped_at = 0;
  static unsigned long drawn_at = 0;

  if (button_pressed(button_mode)) {
    poti_mode = !poti_mode;
    moisture = -1;  // Wert der neuen Quelle sofort uebernehmen
    measure();
    draw_lcd();
    Serial.println(poti_mode ? "Modus: POTI" : "Modus: SENSOR");
  }

  if (millis() - measured_at >= MEASURE_INTERVAL_MS) {
    measured_at = millis();
    measure();
  }

  if (millis() - stepped_at >= SERVO_STEP_MS) {
    stepped_at = millis();
    step_lever();
  }

  if (millis() - drawn_at >= LCD_INTERVAL_MS) {
    drawn_at = millis();
    draw_lcd();
  }
}
