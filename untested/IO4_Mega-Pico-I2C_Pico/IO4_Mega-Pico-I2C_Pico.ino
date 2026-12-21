// IO4 Pico: Status vom Mega auf dem OLED, 2 Taster
// Taster 1 (GP14): OLED fuer 1 Minute einschalten
// Taster 2 (GP15): Buzzer am Mega ON/OFF umschalten
// Board: Raspberry Pi Pico W (Arduino-Pico Core von Earle Philhower)
// Autor: claude-sonnet-5-5
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1327.h>

const uint8_t OLED_ADDR = 0x3D;  // A0-Jumper offen. Gebrueckt: 0x3C
const uint8_t PICO_ADDR = 0x42;  // eigene Adresse am Bus zum Mega
const int BUTTON_OLED_PIN = 14;    // gegen GND, INPUT_PULLUP
const int BUTTON_BUZZER_PIN = 15;  // gegen GND, INPUT_PULLUP
const unsigned long OLED_ON_MS = 60000;   // 1 Minute
const unsigned long DEBOUNCE_MS = 50;
const unsigned long LINK_TIMEOUT_MS = 3000;  // Mega gilt danach als nicht erreichbar

Adafruit_SSD1327 display(128, 128, &Wire, -1, 1000000);

float humidity = -1;  // -1 = noch keine Feuchte
int level = 0;
bool buzzer_on = true;
unsigned long last_status = 0;
bool have_status = false;

bool oled_on = false;
unsigned long oled_on_since = 0;
bool redraw = true;

// von den I2C-Interrupts beschrieben
volatile uint8_t rx_data[4];
volatile bool rx_new = false;
volatile bool toggle_pending = false;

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

void oled_set(bool on) {
  oled_on = on;
  display.oled_command(on ? SSD1327_DISPLAYON : SSD1327_DISPLAYOFF);
  if (on) {
    oled_on_since = millis();
    redraw = true;
  }
}

void draw() {
  display.clearDisplay();
  display.setTextColor(SSD1327_WHITE);

  display.setTextSize(1);
  display.setCursor(4, 4);
  display.print("Mega-Status");

  display.setTextSize(2);
  display.setCursor(4, 24);
  display.print("H ");
  if (humidity < 0) {
    display.print("--");
  } else {
    display.print(humidity, 1);
    display.print("%");
  }

  display.setCursor(4, 50);
  display.print("Stufe ");
  display.print(level);

  display.setCursor(4, 76);
  display.print("Buzzer ");
  display.print(buzzer_on ? "ON" : "OFF");

  display.setTextSize(1);
  display.setCursor(4, 108);
  unsigned long left = (OLED_ON_MS - (millis() - oled_on_since)) / 1000;
  display.print(have_status && millis() - last_status < LINK_TIMEOUT_MS ? "Mega ok" : "Mega ?");
  display.print("  aus in ");
  display.print(left);
  display.print(" s");
  display.display();
}

// Mega schreibt (R/W = 0): 4 Byte Status
void on_receive(int count) {
  if (count == 4) {
    for (int i = 0; i < 4; i++) {
      rx_data[i] = Wire1.read();
    }
    rx_new = true;
  }
  while (Wire1.available()) {
    Wire1.read();
  }
}

// Mega liest (R/W = 1): 1 = Buzzer umschalten
void on_request() {
  Wire1.write(toggle_pending ? 1 : 0);
  toggle_pending = false;
}

void read_status() {
  if (!rx_new) {
    return;
  }
  noInterrupts();
  int16_t h10 = (int16_t)((rx_data[0] << 8) | rx_data[1]);
  level = rx_data[2];
  buzzer_on = (rx_data[3] != 0);
  rx_new = false;
  interrupts();

  humidity = h10 / 10.0;
  last_status = millis();
  have_status = true;
  redraw = true;
}

void setup() {
  Serial.begin(115200);
  Wire1.setSDA(6);   // GP6, Pin 9, ueber Pegelwandler zu D20
  Wire1.setSCL(7);   // GP7, Pin 10, ueber Pegelwandler zu D21
  Wire1.begin(PICO_ADDR);  // mit Adresse = Slave
  Wire1.onReceive(on_receive);
  Wire1.onRequest(on_request);

  pinMode(BUTTON_OLED_PIN, INPUT_PULLUP);
  pinMode(BUTTON_BUZZER_PIN, INPUT_PULLUP);

  Wire.setSDA(4);  // GP4, Pin 6
  Wire.setSCL(5);  // GP5, Pin 7

  delay(500);  // OLED nach dem Einstecken anlaufen lassen
  while (!display.begin(OLED_ADDR)) {  // wiederholen statt haengen bleiben
    Serial.println("OLED nicht gefunden: Verdrahtung und Adresse pruefen");
    delay(1000);
  }
  oled_set(false);  // Display startet aus, Taster 1 schaltet es ein
}

void loop() {
  read_status();

  if (button_pressed(button_oled)) {
    oled_set(true);  // erneuter Druck startet die Minute neu
    Serial.println("OLED ein");
  }

  if (button_pressed(button_buzzer)) {
    toggle_pending = true;  // der Mega holt das beim naechsten Lesen ab
    Serial.println("Buzzer umschalten");
  }

  if (oled_on) {
    if (millis() - oled_on_since >= OLED_ON_MS) {
      oled_set(false);
    } else {
      static unsigned long last_draw = 0;
      if (redraw || millis() - last_draw >= 1000) {  // Restzeit jede Sekunde
        last_draw = millis();
        redraw = false;
        draw();
      }
    }
  }
}
