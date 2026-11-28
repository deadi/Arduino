#include "mario.h"
//#include "knightrider.h"

const int BUZZER_PIN = 9;

void setup() {
  pinMode(BUZZER_PIN, OUTPUT);
}

void loop() {
  playMario(BUZZER_PIN);
  //playKnightRider(BUZZER_PIN);
  delay(10000);
}
