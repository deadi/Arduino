// Smoke Test: Adafruit 1.5" 128x128 Grayscale OLED (SSD1327), I2C ueber STEMMA QT
// Autor: claude-sonnet-5-5
#include <Wire.h>
#include <U8g2lib.h>

const uint8_t OLED_ADDR = 0x3D;  // A0-Jumper offen. Gebrueckt: 0x3C

// "_1_" = Seitenpuffer: braucht wenig RAM
U8G2_SSD1327_MIDAS_128X128_1_HW_I2C display(U8G2_R0, U8X8_PIN_NONE);

unsigned long counter = 0;

void setup() {
  Serial.begin(9600);
  Wire.begin();

  Wire.beginTransmission(OLED_ADDR);
  if (Wire.endTransmission() == 0) {
    Serial.println("OLED gefunden");
  } else {
    Serial.println("OLED nicht gefunden: Verdrahtung und Adresse pruefen");
  }

  display.setI2CAddress(OLED_ADDR * 2);  // U8g2 erwartet die 8-Bit-Adresse
  display.begin();
}

void loop() {
  display.firstPage();
  do {
    display.drawFrame(0, 0, 128, 128);
    display.setFont(u8g2_font_ncenB10_tr);
    display.drawStr(10, 24, "Smoke Test");
    display.drawStr(10, 44, "SSD1327");
    display.setCursor(10, 70);
    display.print(counter);
    display.drawBox(10, 90, counter % 108, 12);
  } while (display.nextPage());

  Serial.println(counter);
  counter++;
  delay(200);
}
