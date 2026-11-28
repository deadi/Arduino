#define DEBUG  // "Schalter" zum Aktivieren

#ifdef DEBUG
#define DEBUG_PRINT(x) Serial.print(x)
#define DEBUG_PRINTLN(x) Serial.println(x)
#else
#define DEBUG_PRINT(x)
#define DEBUG_PRINTLN(x)
#endif

#include "pitches.h"

// notes in the melody:
int melody[] = {
  NOTE_C5, NOTE_D5, NOTE_E5, NOTE_F5, NOTE_G5, NOTE_A5, NOTE_B5, NOTE_C6
};

int duration = 100;  // 100 milliseconds

void setup() {
  Serial.begin(9600);
  pinMode(8, OUTPUT);
}

void loop() {
  for (int thisNote = 0; thisNote < 8; thisNote++) {
    // pin 8 outputs the sound, every scale is 0.5 second
    tone(8, melody[thisNote], duration);
    delay(200);
  }

  for (int thisNote = 7; thisNote >= 0; thisNote--) {
    // pin 8 outputs the sound, every scale is 0.5 second
    tone(8, melody[thisNote], duration);
    delay(200);
  }

  digitalWrite(9, HIGH);
  delay(500);
  digitalWrite(9, LOW);

  // restart after two seconds
  delay(2000);
}