#ifndef KNIGHTRIDER_H
#define KNIGHTRIDER_H

#include "pitches.h"

// Knight Rider Thema, tiefe Lage (e-Moll), Naeherung aus dem Gedaechtnis
// Tempo: Notenlaenge = 1000 / tempo ms (16 = Sechzehntel, 8 = Achtel, 4 = Viertel, 2 = halbe)

const int knightMelody[] = {
  // Bass-Riff
  NOTE_E3, NOTE_E3, NOTE_E3, NOTE_E3, NOTE_E3, NOTE_E3, NOTE_G3, NOTE_E3,
  NOTE_E3, NOTE_E3, NOTE_E3, NOTE_E3, NOTE_E3, NOTE_E3, NOTE_A3, NOTE_G3,
  // Bass-Riff wiederholt
  NOTE_E3, NOTE_E3, NOTE_E3, NOTE_E3, NOTE_E3, NOTE_E3, NOTE_G3, NOTE_E3,
  NOTE_E3, NOTE_E3, NOTE_E3, NOTE_E3, NOTE_E3, NOTE_E3, NOTE_A3, NOTE_G3,
  // Melodie
  NOTE_B3, NOTE_E4, NOTE_FS4, NOTE_G4, NOTE_FS4, NOTE_E4, NOTE_B3,
  // Bass-Riff
  NOTE_E3, NOTE_E3, NOTE_E3, NOTE_E3, NOTE_E3, NOTE_E3, NOTE_G3, NOTE_E3,
  NOTE_E3, NOTE_E3, NOTE_E3, NOTE_E3, NOTE_E3, NOTE_E3, NOTE_A3, NOTE_G3
};

const int knightTempo[] = {
  16, 16, 16, 16, 16, 16, 16, 16,
  16, 16, 16, 16, 16, 16, 16, 16,

  16, 16, 16, 16, 16, 16, 16, 16,
  16, 16, 16, 16, 16, 16, 16, 16,

  4, 8, 8, 4, 8, 8, 2,

  16, 16, 16, 16, 16, 16, 16, 16,
  16, 16, 16, 16, 16, 16, 16, 16
};

const int KNIGHT_LENGTH = sizeof(knightMelody) / sizeof(knightMelody[0]);

// Spielt das Thema auf buzzerPin (blockierend)
inline void playKnightRider(int buzzerPin) {
  for (int i = 0; i < KNIGHT_LENGTH; i++) {
    int noteDuration = 1000 / knightTempo[i];
    if (knightMelody[i] != NOTE_REST) {
      tone(buzzerPin, knightMelody[i], noteDuration);
    }
    delay(noteDuration * 1.3);
    noTone(buzzerPin);
  }
}

#endif
