// Smoke Test: Pico W + Adafruit 1.5" 128x128 Grayscale OLED (SSD1327), I2C
// Autor: claude-sonnet-5-5
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1327.h>

const uint8_t OLED_ADDR = 0x3D;  // A0-Jumper offen. Gebrueckt: 0x3C

Adafruit_SSD1327 display(128, 128, &Wire, -1, 1000000);

unsigned long counter = 0;

void setup() {
  Serial.begin(115200);
  delay(2000);

  Wire.setSDA(4);  // GP4, Pin 6
  Wire.setSCL(5);  // GP5, Pin 7

  delay(500);      // OLED nach dem Einstecken anlaufen lassen
  while (!display.begin(OLED_ADDR)) {  // wiederholen statt haengen bleiben
    Serial.println("OLED nicht gefunden: Verdrahtung und Adresse pruefen");
    delay(1000);
  }
  Serial.println("OLED gefunden");
}

void loop() {
  display.clearDisplay();
  display.setTextColor(SSD1327_WHITE);
  display.setTextSize(2);
  display.setCursor(4, 4);
  display.print("Smoke Test");
  display.setTextSize(1);
  display.setCursor(4, 28);
  display.print("Zaehler: ");
  display.print(counter);

  // 16 Graustufen als Balken, 0 = schwarz, 15 = volle Helligkeit
  for (int level = 0; level < 16; level++) {
    display.fillRect(level * 8, 50, 8, 40, level);
  }
  display.drawRect(0, 49, 128, 42, SSD1327_WHITE);

  display.setCursor(4, 104);
  display.print("Chip-Temp: ");
  display.print(analogReadTemp(), 1);
  display.print(" C");
  display.display();

  Serial.println(counter);
  counter++;
  delay(1000);
}
