---
type: note
tags:
  - "#arduino"
  - "#cpp"
  - "#hardware"
related:
  - "[[CS1-Hardwarenahe-Programmierung]]"
  - "[[modularbeit_hw_prog]]"
source: Adi Eberhard
aliases:
  - Pico W OLED
  - SSD1327
---
## Hardware
- Raspberry Pi Pico W (RP2040 mit WLAN), 3,3-V-Logik, 264 KB SRAM [4]
- Adafruit Grayscale 1.5" 128x128 OLED, SSD1327, STEMMA QT (Produkt 4741), I2C im Auslieferungszustand [1]

## Smoke Test: OLED mit Adafruit-Bibliothek
Smoke Test: claude-sonnet-5-5, nicht aus Herstellerunterlagen übernommen, Quellen [1] [2] [3] [4].

### Verdrahtung
| STEMMA-QT-Kabel | OLED | Pico W         |
| --------------- | ---- | -------------- |
| rot             | VIN  | 3V3(OUT), Pin 36 |
| schwarz         | GND  | GND, Pin 38    |
| blau            | Data | GP4 (SDA), Pin 6 |
| gelb            | Clk  | GP5 (SCL), Pin 7 |

- Pico W ausgesteckt verdrahten. Die GPIOs vertragen keine 5 V. [4]
- Adresse `0x3D` (A0-Jumper offen), gebrückt `0x3C`. [1]

### Arduino IDE
1. File > Preferences > Additional boards manager URLs: `https://github.com/earlephilhower/arduino-pico/releases/download/global/package_rp2040_index.json` [3]
2. Boards Manager: `Raspberry Pi Pico/RP2040` (Earle F. Philhower) installieren.
3. Tools > Board: `Raspberry Pi Pico W`.
4. Library Manager: `Adafruit SSD1327` installieren, Abhängigkeiten (`Adafruit GFX`, `Adafruit BusIO`) mit installieren. [2]
5. Erster Upload: BOOTSEL gedrückt halten und Pico einstecken. [3]

### Sketch
```cpp
// Smoke Test: Pico W + Adafruit 1.5" 128x128 Grayscale OLED (SSD1327), I2C
// Autor: claude-sonnet-5-5
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1327.h>

const uint8_t OLED_ADDR = 0x3D;  // A0-Jumper offen. Gebrueckt: 0x3C

Adafruit_SSD1327 display(128, 128, &Wire, -1, 1000000);

unsigned long counter = 0;

void setup() {
  Serial.begin(115200);
  delay(2000);

  Wire.setSDA(4);  // GP4, Pin 6
  Wire.setSCL(5);  // GP5, Pin 7

  delay(500);      // OLED nach dem Einstecken anlaufen lassen
  while (!display.begin(OLED_ADDR)) {  // wiederholen statt haengen bleiben
    Serial.println("OLED nicht gefunden: Verdrahtung und Adresse pruefen");
    delay(1000);
  }
  Serial.println("OLED gefunden");
}

void loop() {
  display.clearDisplay();
  display.setTextColor(SSD1327_WHITE);
  display.setTextSize(2);
  display.setCursor(4, 4);
  display.print("Smoke Test");
  display.setTextSize(1);
  display.setCursor(4, 28);
  display.print("Zaehler: ");
  display.print(counter);

  // 16 Graustufen als Balken, 0 = schwarz, 15 = volle Helligkeit
  for (int level = 0; level < 16; level++) {
    display.fillRect(level * 8, 50, 8, 40, level);
  }
  display.drawRect(0, 49, 128, 42, SSD1327_WHITE);

  display.setCursor(4, 104);
  display.print("Chip-Temp: ");
  display.print(analogReadTemp(), 1);
  display.print(" C");
  display.display();

  Serial.println(counter);
  counter++;
  delay(1000);
}
```

### Erklärung
- `Wire.setSDA(4)` / `Wire.setSCL(5)`: legt die I2C-Pins fest, vor `display.begin`.
- `fillRect(..., level)`: der letzte Wert ist die Graustufe 0 bis 15.
- Alle Zeichenbefehle schreiben in den Bildpuffer (8 KB [1]). Erst `display.display()` sendet ihn zum OLED.
- `analogReadTemp()`: Temperatur des Chips, nicht der Raumluft. [5]

### Erwartung und Fehlersuche
- Titel, Zähler, 16 Graustufenbalken und die Chip-Temperatur. Serial Monitor auf 115200.
- `OLED nicht gefunden`: SDA/SCL vertauscht, Versorgung fehlt oder Adresse `0x3C`.
- Kein Port: neu im BOOTSEL-Modus einstecken.
- Der Sketch liegt im Flash und startet nach dem Einstecken **ohne** BOOTSEL von selbst. BOOTSEL startet den Bootloader, dann läuft kein Sketch.
- `No drive to deploy` beim Upload: unter Tools > Port den Pico wählen, sonst BOOTSEL.

## Animation: Pferd beim Trinken
Animation: claude-sonnet-5-5, eigener Code, Bibliothek [2]. Verdrahtung und IDE wie beim Smoke Test. Sketch-Ordner `PicoW_Pferd` mit zwei Dateien.

Ablauf pro Durchlauf (96 Bilder): Kopf senken, trinken mit Wellen und Spritzern, Kopf heben, stehen. Der Schweif pendelt dauernd.

`PicoW_Pferd.ino`:
```cpp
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
```

`horse.h`:
```cpp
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
```

- Das Pferd besteht aus Zeichenprimitiven. `limb` reiht Kreise zu einer Linie mit verjüngtem Ende.
- `headDown` liefert 0 (Kopf oben) bis 1 (Maul im Wasser). Genick und Maul werden dazwischen interpoliert.
- Tempo: `delay(60)`. Trinkdauer: Grenzen 16, 56 und 72 in `headDown`, 16 und 56 auch in `drawHorse`.

## Ausblick: Messwerte ins Dashboard
Zwei Wege, beide über WLAN. Erster Messwert ist die Chip-Temperatur, später zum Beispiel ein Raumsensor.

| Weg | Kette | passt, wenn |
| --- | --- | --- |
| Grafana | Pico W → HTTP → Alloy → Loki → Grafana | Verlauf auswerten, Logs und Werte an einem Ort |
| Home Assistant | Pico W → MQTT → Broker → Home Assistant | Automationen und Smart-Home-Anzeige |

### Weg A: Grafana mit Alloy und Loki
Alloy nimmt über `loki.source.api` Textzeilen an `/loki/api/v1/raw` an und setzt selbst den Zeitstempel. Der Pico braucht deshalb keine Uhrzeit. [6]

`config.alloy`:
```alloy
loki.source.api "picow" {
  http {
    listen_address = "0.0.0.0"
    listen_port    = 9999
  }
  labels     = { job = "picow" }
  forward_to = [loki.write.local.receiver]
}

loki.write "local" {
  endpoint {
    url = "http://loki:3100/loki/api/v1/push"
  }
}
```

`secrets.h` (neben dem Sketch, nicht committen):
```cpp
#pragma once
const char WIFI_SSID[] = "MEIN_WLAN";
const char WIFI_PASS[] = "MEIN_PASSWORT";
const char ALLOY_URL[] = "http://192.168.1.10:9999/loki/api/v1/raw";
```

`PicoW_Loki.ino`:
```cpp
// Ausblick: Pico W sendet die Chip-Temperatur an Grafana Alloy
// Autor: claude-sonnet-5-5
#include <WiFi.h>
#include <HTTPClient.h>
#include "secrets.h"

void setup() {
  Serial.begin(115200);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
}

void loop() {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("Warte auf WLAN");
    delay(1000);
    return;
  }

  String line = "temp=" + String(analogReadTemp(), 1);

  HTTPClient http;
  if (http.begin(ALLOY_URL)) {
    http.addHeader("Content-Type", "text/plain");
    int status = http.POST(line);  // Erfolg: 204
    Serial.println(line + " -> HTTP " + String(status));
    http.end();
  }
  delay(10000);
}
```

Grafana, Panel "Time series", Datenquelle Loki (LogQL):
```
avg_over_time({job="picow"} | logfmt | unwrap temp [1m]) by (job)
```

- Der Endpunkt hat in diesem Beispiel keine Authentisierung. Nur im eigenen Netz betreiben.
- Loki ist ein Logspeicher. Für viele reine Messreihen ist eine Metrikdatenbank (Prometheus, InfluxDB) die übliche Alternative.

### Weg B: Home Assistant über MQTT
Voraussetzung: MQTT-Broker (zum Beispiel Mosquitto) und die MQTT-Integration. Mit MQTT Discovery legt Home Assistant den Sensor selbst an. [7]

| Zweck | Topic | Inhalt |
| --- | --- | --- |
| Anmeldung (retained) | `homeassistant/sensor/picow_temp/config` | JSON unten |
| Messwert | `picow/temp` | `23.4` |

```json
{
  "name": "Chip-Temperatur",
  "unique_id": "picow_temp",
  "state_topic": "picow/temp",
  "unit_of_measurement": "°C",
  "device_class": "temperature",
  "device": { "identifiers": ["picow"], "name": "Pico W" }
}
```

Auf dem Pico zum Beispiel mit der Bibliothek `PubSubClient`. Die Konfigurationsnachricht ist länger als deren Standardpuffer, daher `setBufferSize(512)`.

### Nächste Schritte
- [x] Smoke Test OLED auf der Hardware
- [ ] Weg wählen: Grafana oder Home Assistant
- [ ] Wert auf dem OLED anzeigen und gleichzeitig senden

# Quellenangabe
1. Adafruit, Adafruit Grayscale 1.5" 128x128 OLED Display (Learn Guide): https://learn.adafruit.com/adafruit-grayscale-1-5-128x128-oled-display
2. Adafruit, Adafruit_SSD1327 (Bibliothek und Beispiele): https://github.com/adafruit/Adafruit_SSD1327
3. Earle F. Philhower, arduino-pico, Installation: https://arduino-pico.readthedocs.io/en/latest/install.html
4. Raspberry Pi, Pico W Datasheet: https://datasheets.raspberrypi.com/picow/pico-w-datasheet.pdf
5. arduino-pico, Analog I/O (`analogReadTemp`): https://arduino-pico.readthedocs.io/en/latest/analog.html
6. Grafana Labs, loki.source.api: https://grafana.com/docs/alloy/latest/reference/components/loki/loki.source.api/
7. Home Assistant, MQTT (Discovery): https://www.home-assistant.io/integrations/mqtt/
