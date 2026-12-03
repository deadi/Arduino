#ifndef MELODIE_H
#define MELODIE_H

#include "pitches.h"

// Eigene kurze Spielmelodie im Chiptune-Stil. Komposition: claude-sonnet-5-5
// Tempo: Notenlaenge = 1000 / tempo ms (12 = Achtel)

const int MELODIE_LENGTH = 16;

const int melodie[MELODIE_LENGTH] = {
  NOTE_A5, NOTE_C6, NOTE_D6, NOTE_REST, NOTE_D6, NOTE_F6, NOTE_D6, NOTE_C6,
  NOTE_A5, NOTE_REST, NOTE_G5, NOTE_A5, NOTE_C6, NOTE_E6, NOTE_D6, NOTE_REST
};

const int melodieTempo[MELODIE_LENGTH] = {
  12, 12, 12, 12, 12, 12, 12, 12,
  12, 12, 12, 12, 12, 12, 12, 12
};

// Spielt die Melodie auf buzzerPin (blockierend)
inline void playMelodie(int buzzerPin) {
  for (int i = 0; i < MELODIE_LENGTH; i++) {
    int noteDuration = 1000 / melodieTempo[i];
    if (melodie[i] != NOTE_REST) {
      tone(buzzerPin, melodie[i], noteDuration);
    }
    delay(noteDuration * 1.3);  // Pause zwischen den Noten
    noTone(buzzerPin);
  }
}

#endif
