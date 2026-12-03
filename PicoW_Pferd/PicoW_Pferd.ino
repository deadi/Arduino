// Pico W + SSD1327 128x128: Pferd beim Trinken
// Autor: claude-sonnet-5-5
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1327.h>
#include "horse.h"

const uint8_t OLED_ADDR = 0x3D;

Adafruit_SSD1327 display(128, 128, &Wire, -1, 1000000);

int frame = 0;

void setup() {
  Serial.begin(115200);
  Wire.setSDA(4);  // GP4, Pin 6
  Wire.setSCL(5);  // GP5, Pin 7
  delay(500);      // OLED nach dem Einstecken anlaufen lassen
  while (!display.begin(OLED_ADDR)) {  // wiederholen statt haengen bleiben
    Serial.println("OLED nicht gefunden");
    delay(1000);
  }
}

void loop() {
  display.clearDisplay();
  drawHorse(display, frame);
  display.display();
  frame = (frame + 1) % (CYCLE * 100);
  delay(60);
}
