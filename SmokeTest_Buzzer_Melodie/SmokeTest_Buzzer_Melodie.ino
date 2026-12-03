#include "melodie.h"

const int BUZZER_PIN = 9;

void setup() {
  pinMode(BUZZER_PIN, OUTPUT);
}

void loop() {
  playMelodie(BUZZER_PIN);
  delay(10000);
}
