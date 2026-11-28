#ifndef MARIO_H
#define MARIO_H

#include "pitches.h"

// Super Mario Bros. Anfangssequenz (erste Phrase des Hauptthemas)
// Tempo: Notenlaenge = 1000 / tempo ms (12 = Achtel, 9 = Triole)

const int MARIO_LENGTH = 16;

const int marioMelody[MARIO_LENGTH] = {
  NOTE_E6, NOTE_E6, NOTE_REST, NOTE_E6, NOTE_REST, NOTE_C6, NOTE_E6, NOTE_REST,
  NOTE_G6, NOTE_REST, NOTE_REST, NOTE_REST, NOTE_G5, NOTE_REST, NOTE_REST, NOTE_REST
};

const int marioTempo[MARIO_LENGTH] = {
  12, 12, 12, 12, 12, 12, 12, 12,
  12, 12, 12, 12, 12, 12, 12, 12
};

// Spielt die Sequenz auf buzzerPin (blockierend)
inline void playMario(int buzzerPin) {
  for (int i = 0; i < MARIO_LENGTH; i++) {
    int noteDuration = 1000 / marioTempo[i];
    if (marioMelody[i] != NOTE_REST) {
      tone(buzzerPin, marioMelody[i], noteDuration);
    }
    delay(noteDuration * 1.3);  // Pause zwischen den Noten
    noTone(buzzerPin);
  }
}

#endif
