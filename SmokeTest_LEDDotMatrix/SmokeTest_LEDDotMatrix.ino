#include <LedControl.h>

const int DIN_PIN = 51;
const int CLK_PIN = 52;
const int CS_PIN = 53;
const int NUM_DEVICES = 4;  // 1 bei einzelnem 8x8-Modul

LedControl lc = LedControl(DIN_PIN, CLK_PIN, CS_PIN, NUM_DEVICES);

void setup() {
  for (int d = 0; d < NUM_DEVICES; d++) {
    lc.shutdown(d, false);  // Wake-up, Chip startet im Power-down
    lc.setIntensity(d, 2);  // 0..15
    lc.clearDisplay(d);
  }
}

void loop() {
  // 1. alle LEDs an
  for (int d = 0; d < NUM_DEVICES; d++) {
    for (int row = 0; row < 8; row++) {
      lc.setRow(d, row, 0xFF);
    }
  }
  delay(1000);

  // 2. Zeilen nacheinander (Reihenfolge und Verdrahtung pruefen)
  for (int d = 0; d < NUM_DEVICES; d++) {
    lc.clearDisplay(d);
    for (int row = 0; row < 8; row++) {
      lc.setRow(d, row, 0xFF);
      delay(150);
      lc.setRow(d, row, 0x00);
    }
  }

  // 3. Spalten nacheinander
  for (int d = 0; d < NUM_DEVICES; d++) {
    for (int col = 0; col < 8; col++) {
      lc.setColumn(d, col, 0xFF);
      delay(150);
      lc.setColumn(d, col, 0x00);
    }
  }
}