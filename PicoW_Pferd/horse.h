// Zeichnet ein trinkendes Pferd. Autor: claude-sonnet-5-5
#pragma once
#include <math.h>

const int CYCLE = 96;  // Bilder pro Durchlauf

// Dicke Linie mit verjuengtem Ende
template <typename D>
void limb(D &d, float x0, float y0, float x1, float y1,
          float r0, float r1, int color) {
  for (int i = 0; i <= 24; i++) {
    float t = i / 24.0f;
    d.fillCircle(lroundf(x0 + (x1 - x0) * t), lroundf(y0 + (y1 - y0) * t),
                 lroundf(r0 + (r1 - r0) * t), color);
  }
}

// 0 = Kopf oben, 1 = Maul im Wasser
float headDown(int f) {
  float t;
  if (f < 16) t = f / 16.0f;
  else if (f < 56) t = 1.0f;
  else if (f < 72) t = (72 - f) / 16.0f;
  else t = 0.0f;
  return t * t * (3 - 2 * t);  // weich anfahren und bremsen
}

template <typename D>
void drawHorse(D &d, int frame) {
  int f = frame % CYCLE;
  bool drinking = f >= 16 && f < 56;
  float t = headDown(f);
  float sip = drinking ? ((f / 3) % 2) : 0;  // Schluckbewegung

  // Boden und Trog
  d.drawFastHLine(0, 112, 128, 5);
  d.fillRect(86, 103, 40, 9, 4);
  d.fillRect(88, 103, 36, 4, 7);  // Wasser

  // hintere Beine (dunkler, weiter weg)
  limb(d, 30, 74, 34, 110, 3, 2, 6);
  limb(d, 66, 74, 62, 110, 3, 2, 6);

  // Schweif, pendelt
  float swing = sinf(frame * 0.2f) * 4;
  limb(d, 24, 62, 14 + swing / 2, 76, 3, 3, 5);
  limb(d, 14 + swing / 2, 76, 14 + swing, 96, 3, 1, 5);

  // Rumpf
  limb(d, 34, 68, 66, 68, 14, 13, 11);
  d.fillCircle(32, 66, 13, 11);

  // vordere Beine
  limb(d, 28, 72, 24, 90, 5, 3, 11);
  limb(d, 24, 90, 26, 110, 2, 2, 11);
  limb(d, 70, 72, 72, 90, 5, 3, 11);
  limb(d, 72, 90, 72, 110, 2, 2, 11);
  d.fillRect(23, 108, 7, 4, 4);  // Hufe
  d.fillRect(69, 108, 7, 4, 4);

  // Hals und Kopf: zwischen "oben" und "unten" interpoliert
  float px = 90 + t * 6;            // Genick
  float py = 34 + t * 48 + sip;
  float mx = 111 - t * 7;           // Maul
  float my = 47 + t * 56 + sip;
  limb(d, 68, 64, px, py, 11, 6, 11);
  limb(d, px, py, mx, my, 7, 3, 11);

  // Maehne, Ohr, Auge, Nuester
  limb(d, 64, 55, px - 3, py - 6, 2, 2, 5);
  d.fillTriangle(px - 3, py - 5, px + 1, py - 15, px + 4, py - 5, 11);
  int ex = lroundf(px + (mx - px) * 0.25f + 2);
  int ey = lroundf(py + (my - py) * 0.25f - 1);
  d.fillCircle(ex, ey, 1, 0);
  d.drawPixel(lroundf(mx + 1), lroundf(my - 1), 0);

  // Wasseroberflaeche vor dem Maul, Wellenringe beim Trinken
  d.drawFastHLine(88, 104, 36, 9);
  if (drinking) {
    int r = (f % 8) + 3;
    d.drawFastHLine(mx - r - 3, 104, 3, 15);
    d.drawFastHLine(mx + r, 104, 3, 15);
    if (f % 8 > 3) d.drawPixel(mx - r, 101, 15);  // Spritzer
  }
}
