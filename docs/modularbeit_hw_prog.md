---
type: modularbeit
tags:
  - "#arduino"
  - "#cpp"
related:
  - "[[CS1-Hardwarenahe-Programmierung]]"
source: Adi Eberhard
aliases:
---
## Digital Output
Product: MAX7219-DotMatrix-Module-V02

### Smoke Test: LEDDotMatrix
Board: ELEGOO Mega 2560 (Starter Kit), Arduino-Mega-2560-kompatibel. Siehe [[L1_arduino]].
Smoke Test: claude-sonnet-5-5, nicht aus Herstellerunterlagen übernommen, Quellen [1] [2] [3].

#### Verdrahtung (Eingangsseite des Moduls, IN)
| Modul | Mega 2560  |
| ----- | ---------- |
| VCC   | 5V         |
| GND   | GND        |
| DIN   | D51 (MOSI) |
| CS    | D53 (SS)   |
| CLK   | D52 (SCK)  |

- Kabel am Eingang (IN) anschliessen, nicht am Ausgang (OUT, für Kaskadierung).
- Mega ausgesteckt verdrahten. D51/D52/D53 sind die Hardware-SPI-Pins des Mega (beim Uno D11/D13/D10). `LedControl` schaltet per Software, jeder freie Digitalpin funktioniert. Ein 8x8-Modul zieht bei voller Helligkeit bis ca. 300 mA, daher Helligkeit im Test niedrig halten. 4-in-1-Module (FC-16) bei voller Helligkeit nicht über USB betreiben.

#### Bibliothek
Arduino-IDE: Sketch > Include Library > Manage Libraries > `LedControl` von Eberhard Fahle (v1.0.6) installieren. Autorangabe in der Bibliotheksverwaltung prüfen, ähnliche Namen (LedController, MaxLedControl) nicht verwechseln.

#### Sketch
```cpp
#include <LedControl.h>

const int DIN_PIN = 51;
const int CLK_PIN = 52;
const int CS_PIN = 53;
const int NUM_DEVICES = 1;  // 1 bei einzelnem 8x8-Modul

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
```

#### Erklärung
- **Konstanten und Objekt:** `DIN_PIN`, `CLK_PIN`, `CS_PIN` benennen die drei Datenleitungen. `LedControl(DIN, CLK, CS, n)` erzeugt ein Objekt `lc`, das `n` kaskadierte MAX7219-Chips ansteuert. Jeder Chip ist ein Gerät mit Index `0..n-1`, der Index `d` wählt das Modul.
- **Ansteuerung:** Der MAX7219 ist ein Schieberegister-Treiber. `lc` schiebt Bits seriell über DIN im Takt von CLK ein. Die steigende Flanke von CS (Load) übernimmt die Daten in den Chip. Das Multiplexing der 64 LEDs übernimmt der Chip selbst, der Arduino muss nicht ständig auffrischen.
- **`setup()`:**
  - `shutdown(d, false)`: Chip aufwecken, er startet im Power-down.
  - `setIntensity(d, 2)`: Helligkeit 0..15.
  - `clearDisplay(d)`: Speicher des Chips löschen, sonst Zufallsmuster.
- **`loop()`, Phase 1:** `setRow(d, row, 0xFF)` setzt eine Zeile als Bitmaske. `0xFF` = 8 Bits = alle 8 LEDs an. Zwei Schleifen: über Module `d`, über Zeilen `row`.
- **Phase 2:** Jede Zeile kurz an (`0xFF`), 150 ms warten, wieder aus (`0x00`). Die Linie wandert von oben nach unten.
- **Phase 3:** Dasselbe mit `setColumn` für Spalten. Zeilen und Spalten getrennt zu testen zeigt Verdrahtungs- und Orientierungsfehler.
- **Einzelne LED:** `lc.setLed(d, row, col, true)`. Muster als Bitmaske: ein Byte pro Zeile, Bit 7 = linke Spalte.

#### Erwartung und Fehlersuche
- Phase 1: alle LEDs leuchten. Phase 2 und 3: eine Linie wandert durch jedes Modul.
- Nichts leuchtet: `shutdown(d, false)` fehlt, VCC/GND vertauscht, an OUT statt IN angeschlossen, CS/DIN/CLK vertauscht.
- Zufallsmuster: `clearDisplay` fehlt oder loses Kabel (DIN/CLK).
- Nur ein Modul von vier leuchtet: `NUM_DEVICES` zu klein.
- Zeilen/Spalten gedreht oder gespiegelt: bei FC-16-Modulen normal (Hardware-Orientierung), in Software korrigieren.
- Board/Port: Tools > Board > Arduino AVR Boards > Arduino Mega or Mega 2560, Processor ATmega2560, Tools > Port > `/dev/ttyACM0`. Bei Permission denied: Benutzer in Gruppe `uucp` (Arch/Omarchy).

## Digital Input

### Smoke Test: Feuchtigkeit, Ultraschall Sensor

#### HC-SR04 Ultrasonic Sensor 1 PC
Smoke Test: claude-sonnet-5-5, Prinzip und Zahlen nach Hersteller-Datenblatt [4].

| Modul | Mega 2560 |
| ----- | --------- |
| VCC | 5V |
| GND | GND |
| TRIG | D7 |
| ECHO | D8 |

- Prinzip [4]: 10 µs HIGH an TRIG startet eine Messung. Das Modul sendet acht 40-kHz-Pulse, ECHO bleibt HIGH, bis das Echo eintrifft. Distanz = Echo-Zeit × 340 m/s / 2. Messbereich 2 cm bis 4 m, Messintervall über 60 ms.
- Umrechnung: `pulseIn` liefert µs, Schallgeschwindigkeit 0.034 cm/µs, also `cm = us * 0.034 / 2`.

```cpp
const int TRIG_PIN = 7;
const int ECHO_PIN = 8;
const int LED_PIN = LED_BUILTIN;  // D13, onboard
const int LIMIT_CM = 20;

void setup() {
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  pinMode(LED_PIN, OUTPUT);
  Serial.begin(9600);
}

void loop() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  long us = pulseIn(ECHO_PIN, HIGH, 30000);  // Timeout 30 ms, ca. 5 m
  float cm = us * 0.034 / 2;

  Serial.print(cm);
  Serial.println(" cm");

  if (us > 0 && cm < LIMIT_CM) {
    digitalWrite(LED_PIN, HIGH);
  }
  else {
    digitalWrite(LED_PIN, LOW);
  }
  delay(100);
}
```
- Erwartung: Serieller Monitor (9600 Baud) zeigt Distanz, LED an Board leuchtet unter 20 cm. `us == 0` = kein Echo (Timeout), wird als "weit weg" behandelt.
- Messwerte (eigener Lauf, Serieller Monitor mit Toggle Autoscroll):
```
0.00 cm
0.00 cm
0.00 cm
0.00 cm
0.00 cm
10.22 cm
7.26 cm
8.98 cm
6.41 cm
6.31 cm
6.41 cm
0.00 cm
0.00 cm
```
- Auswertung: `0.00 cm` = `pulseIn` Timeout, kein Echo (nichts im Messbereich oder Fläche reflektiert nicht zum Sensor). Die Werte dazwischen (6 bis 10 cm) liegen unter `LIMIT_CM` 20, die LED muss dann leuchten.
- Fehlersuche: dauerhaft 0 cm: TRIG/ECHO vertauscht oder GND nicht verbunden. Zufallswerte: weiche oder schräge Fläche [4].

#### DHT11 Temperature and Humidity Module 1 PC
Smoke Test: claude-sonnet-5-5, Daten, Bibliothek und Code nach ELEGOO-Wiki [5], auf Mega 2560 übertragen (Pin D2 statt GPIO 18 des ESP32 im Wiki).

| Modul KY-015 | Mega 2560 |
| ------------ | --------- |
| S (DATA) | D2 |
| Vin (mittlerer Pin) | 5V |
| GND | GND |

- Das Wiki-Schema [5] verbindet Vin mit 3.3 V des ESP32. Das liegt unter dem angegebenen Bereich von 3.5 bis 5.5 V, funktioniert mit 3.5 V.
- Daten [5]: Luftfeuchte 20 bis 90 % RH, ±5 % RH bei 25 °C, Temperatur 0 bis 50 °C, Auflösung 8 Bit. Messintervall mehr als 2 s.
- Bibliothek `dht_nonblocking` liegt dem Beispiel bei [5]: `dht11_example.zip` vom Wiki laden, entpacken, `dht_nonblocking.h` und `dht_nonblocking.cpp` in den Sketch-Ordner neben die `.ino` legen. Keine Installation über den Library Manager.

```cpp
#include "dht_nonblocking.h"

#define DHT_SENSOR_TYPE DHT_TYPE_11

static const int DHT_SENSOR_PIN = 2;
DHT_nonblocking dht_sensor(DHT_SENSOR_PIN, DHT_SENSOR_TYPE);

void setup() {
  Serial.begin(9600);
}

static bool measure_environment(float *temperature, float *humidity) {
  static unsigned long measurement_timestamp = millis();

  if (millis() - measurement_timestamp > 3000ul) {
    if (dht_sensor.measure(temperature, humidity) == true) {
      measurement_timestamp = millis();
      return true;
    }
  }
  return false;
}

void loop() {
  float temperature;
  float humidity;

  if (measure_environment(&temperature, &humidity) == true) {
    Serial.print("T = ");
    Serial.print(temperature, 1);
    Serial.print(" deg. C, H = ");
    Serial.print(humidity, 1);
    Serial.println("%");
  }
}
```
- Ordnerstruktur: 
```
~/Arduino/SmokeTest_DHT11/
├── SmokeTest_DHT11.ino
├── dht_nonblocking.h
└── dht_nonblocking.cpp
```

- Erwartung: alle 3 s eine Zeile im Seriellen Monitor (9600 Baud)

Messung: Sensor angehaucht (Zeile 3 bis 11), danach Abklingen. Zeit = Zeilennummer × 3 s.

| Zeit (s) | Ausgabe | Bemerkung |
| -------- | ------- | --------- |
| 3 | `T = 18.0 deg. C, H = 63.0%` | Raumluft |
| 6 | `T = 19.0 deg. C, H = 63.0%` |  |
| 9 | `T = 22.0 deg. C, H = 65.0%` | Anhauchen beginnt |
| 12 | `T = 22.0 deg. C, H = 72.0%` |  |
| 15 | `T = 22.0 deg. C, H = 78.0%` |  |
| 18 | `T = 22.0 deg. C, H = 85.0%` |  |
| 21 | `T = 23.0 deg. C, H = 90.0%` |  |
| 24 | `T = 25.0 deg. C, H = 92.0%` |  |
| 27 | `T = 26.0 deg. C, H = 93.0%` |  |
| 30 | `T = 26.0 deg. C, H = 94.0%` |  |
| 33 | `T = 26.0 deg. C, H = 95.0%` | Maximum |
| 36 | `T = 26.0 deg. C, H = 95.0%` |  |
| 39 | `T = 25.0 deg. C, H = 95.0%` | Abklingen beginnt |
| 42 | `T = 25.0 deg. C, H = 95.0%` |  |
| 45 | `T = 25.0 deg. C, H = 95.0%` |  |

- Auswertung: Feuchte steigt von 63 % auf 95 % RH (+32), Temperatur von 18 °C auf 26 °C (+8). Warme, feuchte Atemluft erhöht beide Werte. Die Temperatur springt zuerst (19 auf 22 °C), die Feuchte steigt danach über mehrere Messungen weiter. Nach dem Anhauchen sinken beide nur langsam (Temperatur 26 auf 25 °C, Feuchte bleibt bei 95 %).




## IO1: LEDDotMatrix-Feuchtigkeit
Transfer: claude-sonnet-5-5, kombiniert [[#Digital Input]] (DHT11) und [[#Digital Output]] (LEDDotMatrix), Quellen [2] [5].

Ziel: eine konstante, horizontale Linie. Die Höhe der Linie zeigt die Luftfeuchte. 40 % RH = unterste Reihe, 80 % RH = oberste Reihe, 8 Reihen total.

### Intervall
- 8 Reihen (0 bis 7) haben 7 Schritte dazwischen.
- Intervall = (80 − 40) / (8 − 1) = 40 / 7 ≈ 5.71 % RH pro Reihe.
- Reihe = (Feuchte − 40) / 5.71, auf die nächste ganze Zahl gerundet, begrenzt auf 0 bis 7. Werte unter 40 % zeigen Reihe 0, Werte über 80 % Reihe 7.

| Reihe | Soll-Feuchte | Bereich (Rundung) |
| ----- | ------------ | ----------------- |
| 0 (unten) | 40.0 % | unter 42.9 % |
| 1 | 45.7 % | 42.9 bis 48.6 % |
| 2 | 51.4 % | 48.6 bis 54.3 % |
| 3 | 57.1 % | 54.3 bis 60.0 % |
| 4 | 62.9 % | 60.0 bis 65.7 % |
| 5 | 68.6 % | 65.7 bis 71.4 % |
| 6 | 74.3 % | 71.4 bis 77.1 % |
| 7 (oben) | 80.0 % | ab 77.1 % |

Beispiele aus der DHT11-Messung oben: 63 % ergibt Reihe 4, 72 % Reihe 6, 78 % Reihe 7, 95 % Reihe 7 (begrenzt).

### Transfer
- Digital Input: `measure_environment()` liefert alle 3 s die Feuchte (unverändert aus dem DHT11-Smoketest).
- Berechnung: `humidity_to_row()` bildet 40 bis 80 % auf Reihe 0 bis 7 ab.
- Digital Output: `show_line()` löscht die Anzeige und setzt mit `setRow(d, row, 0xFF)` die ganze Reihe auf allen Modulen. `0xFF` = alle 8 LEDs der Reihe.
- Verdrahtung: wie in beiden Smoketests, DHT11 an D2, Dot Matrix an D51, D52, D53, 5V und GND. Keine Pin-Konflikte.
- Reihe 0 ist unten, wenn das Modul so ausgerichtet ist. Ist die Anzeige gedreht, in `show_line()` `7 - row` verwenden.

```cpp
#include <LedControl.h>
#include "dht_nonblocking.h"

#define DHT_SENSOR_TYPE DHT_TYPE_11

static const int DHT_SENSOR_PIN = 2;
const int DIN_PIN = 51;
const int CLK_PIN = 52;
const int CS_PIN = 53;
const int NUM_DEVICES = 1;  // 1 bei einzelnem 8x8-Modul

const float RH_MIN = 40.0;  // unterste Reihe
const float RH_MAX = 80.0;  // oberste Reihe
const int ROWS = 8;

DHT_nonblocking dht_sensor(DHT_SENSOR_PIN, DHT_SENSOR_TYPE);
LedControl lc = LedControl(DIN_PIN, CLK_PIN, CS_PIN, NUM_DEVICES);

void setup() {
  Serial.begin(9600);
  delay(200);  // MAX7219 hochfahren lassen
  for (int d = 0; d < NUM_DEVICES; d++) {
    lc.shutdown(d, false);
    lc.setIntensity(d, 2);
    lc.clearDisplay(d);
  }
}

static bool measure_environment(float *temperature, float *humidity) {
  static unsigned long measurement_timestamp = millis();

  if (millis() - measurement_timestamp > 3000ul) {
    if (dht_sensor.measure(temperature, humidity) == true) {
      measurement_timestamp = millis();
      return true;
    }
  }
  return false;
}

int humidity_to_row(float humidity) {
  float step = (RH_MAX - RH_MIN) / (ROWS - 1);  // 40 / 7 = 5.71 %
  int row = (int)((humidity - RH_MIN) / step + 0.5);
  return constrain(row, 0, ROWS - 1);
}

void show_line(int row) {
  for (int d = 0; d < NUM_DEVICES; d++) {
    lc.clearDisplay(d);
    lc.setRow(d, row, 0xFF);
  }
}

void loop() {
  float temperature;
  float humidity;

  if (measure_environment(&temperature, &humidity) == true) {
    int row = humidity_to_row(humidity);
    show_line(row);

    Serial.print("H = ");
    Serial.print(humidity, 1);
    Serial.print("%, Reihe ");
    Serial.println(row);
  }
}
```
- Ordnerstruktur:
```
~/Arduino/IO1_LEDDotMatrix-Feuchtigkeit/
├── IO1_LEDDotMatrix-Feuchtigkeit.ino
├── dht_nonblocking.h
└── dht_nonblocking.cpp
```
- Erwartung: Nach der ersten Messung (3 s) leuchtet eine Linie. Anhauchen des Sensors lässt sie nach oben wandern, danach sinkt sie langsam. Serieller Monitor: `H = 63.0%, Reihe 4`.

## IO2: LEDDotMatrix-Feuchtigkeit-Ultraschall
Auf Grundlage: [[#IO1 LEDDotMatrix-Feuchtigkeit]]

Transfer: claude-sonnet-5-5, kombiniert [[#HC-SR04 Ultrasonic Sensor 1 PC]] und die Feuchte-Linie, Quellen [2] [4] [5].

Ziel: Night-Rider-Stil. Ein symmetrischer Balken wächst aus der Mitte der Matrix. Unter 100 cm startet er, pro 10 cm Annäherung kommt links und rechts eine Spalte dazu. Die Feuchte-Linie bleibt zusätzlich sichtbar.

### Abbildung Abstand auf Balken
- Start: Abstand unter `START_CM` = 100 cm. Darüber oder ohne Echo (`us == 0`) ist der Balken aus.
- Stufe = (100 − Abstand) / 10, abgerundet, plus 1, begrenzt auf 1 bis `HALF`.
- `HALF` = Spalten je Seite der Mitte = 4 pro Modul. Mit 1 Modul sind das 4 Stufen, mit 4 Modulen 16.
- Die Mitte liegt zwischen Spalte `HALF − 1` und `HALF`. Stufe L schaltet die Spalten `HALF − L` bis `HALF + L − 1` ein, ganze Spaltenhöhe.

| Abstand | Stufe | Spalten (1 Modul) | Maske |
| ------- | ----- | ----------------- | ----- |
| ab 100 cm | 0 | keine | `0x00` |
| 100 bis 90 cm | 1 | 3 und 4 | `0x18` |
| 90 bis 80 cm | 2 | 2 bis 5 | `0x3C` |
| 80 bis 70 cm | 3 | 1 bis 6 | `0x7E` |
| unter 70 cm | 4 | 0 bis 7 | `0xFF` |

Bei 1 Modul ist der Balken ab 70 cm voll. Wer die ganze Strecke 100 bis 0 cm nutzen will: `STEP_CM` auf 25 setzen, oder 4 Module verwenden.

### Konflikte mit der Feuchte-Linie
Beide Teile zeichnen auf dieselbe Matrix. Lösung: Invertierung

1. **`clearDisplay`**: `show_line()` löscht erst die ganze Anzeige. Das würde bei jeder Feuchtemessung (alle 3 s) den Balken löschen. Umgekehrt würde ein Balken die Linie überschreiben. Lösung: nie löschen, sondern bei jeder Änderung die ganze Matrix aus beiden Zuständen neu setzen (`draw()`, alle 8 Reihen).
2. **Gleiche Pixel**: der Balken besteht aus ganzen Spalten und schneidet die Linie. Bei voller Breite (Stufe 4) wäre die Reihe komplett an und die Linie nicht mehr zu erkennen. Lösung: Die Linie **invertiert** den Balken (`mask ^ 0xFF`). Ohne Balken ist die Reihe an, im Balken ist sie aus. Die Höhe bleibt immer ablesbar.
3. **Zeit**: `pulseIn` blockiert bis zu 30 ms, die DHT-Messung läuft alle 3 s. Beides sitzt nacheinander in `loop()`, kein Konflikt. `delay()` darf in `loop()` nicht vorkommen, sonst friert die Anzeige ein. Der Abstand wird alle 100 ms gemessen (Datenblatt: über 60 ms [4]).
4. **Zeichnen nur bei Änderung**: neu gezeichnet wird nur, wenn sich Reihe oder Stufe ändern. Das verhindert Flackern durch Dauerschreiben.
5. **Startzustand**: `humidity_row = -1` zeichnet keine Linie, bis die erste Feuchte gemessen wurde (3 s). Sonst stünde fälschlich eine Linie in Reihe 0.
6. **Kein Konflikt**: Pins (DHT11 an D2, TRIG D7, ECHO D8, Matrix D51 bis D53), 5V und GND teilen sich nur die Schienen. Der Strom steigt, wenn der Balken breit ist, bei Helligkeit 2 unkritisch.

```cpp
#include <LedControl.h>
#include "dht_nonblocking.h"

#define DHT_SENSOR_TYPE DHT_TYPE_11

static const int DHT_SENSOR_PIN = 2;
const int TRIG_PIN = 7;
const int ECHO_PIN = 8;
const int DIN_PIN = 51;
const int CLK_PIN = 52;
const int CS_PIN = 53;
const int NUM_DEVICES = 1;  // 1 bei einzelnem 8x8-Modul

const float RH_MIN = 40.0;  // unterste Reihe
const float RH_MAX = 80.0;  // oberste Reihe
const int ROWS = 8;

const int START_CM = 100;  // darunter startet der Night Rider
const int STEP_CM = 20;    // pro STEP_CM eine Spalte mehr je Seite
const int COLS = 8 * NUM_DEVICES;
const int HALF = COLS / 2;  // Spalten je Seite der Mitte
const unsigned long DISTANCE_INTERVAL_MS = 100;  // Datenblatt: ueber 60 ms

DHT_nonblocking dht_sensor(DHT_SENSOR_PIN, DHT_SENSOR_TYPE);
LedControl lc = LedControl(DIN_PIN, CLK_PIN, CS_PIN, NUM_DEVICES);

int humidity_row = -1;  // -1 = noch keine Feuchte gemessen, keine Linie
int bar_level = 0;      // 0 = aus, 1..HALF = Spalten je Seite

void setup() {
  Serial.begin(9600);
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  delay(200);  // MAX7219 hochfahren lassen
  for (int d = 0; d < NUM_DEVICES; d++) {
    lc.shutdown(d, false);
    lc.setIntensity(d, 2);
    lc.clearDisplay(d);
  }
}

static bool measure_environment(float *temperature, float *humidity) {
  static unsigned long measurement_timestamp = millis();

  if (millis() - measurement_timestamp > 3000ul) {
    if (dht_sensor.measure(temperature, humidity) == true) {
      measurement_timestamp = millis();
      return true;
    }
  }
  return false;
}

int humidity_to_row(float humidity) {
  float step = (RH_MAX - RH_MIN) / (ROWS - 1);  // 40 / 7 = 5.71 %
  int row = (int)((humidity - RH_MIN) / step + 0.5);
  return constrain(row, 0, ROWS - 1);
}

int distance_to_level() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  long us = pulseIn(ECHO_PIN, HIGH, 30000);
  float cm = us * 0.034 / 2;

  if (us == 0 || cm >= START_CM) {
    return 0;
  }
  int steps = (int)((START_CM - cm) / STEP_CM) + 1;
  return constrain(steps, 1, HALF);
}

byte bar_mask(int device, int level) {
  byte mask = 0;
  for (int c = 0; c < 8; c++) {
    int col = 8 * device + c;  // 0..COLS-1, Mitte zwischen HALF-1 und HALF
    if (col >= HALF - level && col < HALF + level) {
      mask |= 0x80 >> c;
    }
  }
  return mask;
}

void draw(int line_row, int level) {
  for (int d = 0; d < NUM_DEVICES; d++) {
    byte mask = bar_mask(d, level);
    for (int r = 0; r < ROWS; r++) {
      // Feuchte-Linie invertiert den Balken, so bleibt sie immer sichtbar
      byte value = (r == line_row) ? (mask ^ 0xFF) : mask;
      lc.setRow(d, r, value);
    }
  }
}

void loop() {
  float temperature;
  float humidity;
  bool changed = false;

  if (measure_environment(&temperature, &humidity) == true) {
    humidity_row = humidity_to_row(humidity);
    changed = true;

    Serial.print("H = ");
    Serial.print(humidity, 1);
    Serial.print("%, Reihe ");
    Serial.println(humidity_row);
  }

  static unsigned long distance_timestamp = 0;
  if (millis() - distance_timestamp >= DISTANCE_INTERVAL_MS) {
    distance_timestamp = millis();
    int new_level = distance_to_level();

    if (new_level != bar_level) {
      bar_level = new_level;
      changed = true;

      Serial.print("Stufe ");
      Serial.println(bar_level);
    }
  }

  if (changed) {
    draw(humidity_row, bar_level);
  }
}
```
- Ordnerstruktur:
```
~/Arduino/IO2_LEDDotMatrix-Feuchtigkeit-Ultraschall/
├── IO2_LEDDotMatrix-Feuchtigkeit-Ultraschall.ino
├── dht_nonblocking.h
└── dht_nonblocking.cpp
```
- Erwartung: Ohne Hindernis steht nur die Feuchte-Linie. Unter 100 cm erscheinen zwei mittlere Spalten, die mit jeder Annäherung um 10 cm links und rechts wachsen. Dort, wo die Linie den Balken kreuzt, ist sie dunkel. Serieller Monitor: `Stufe 2`, `H = 63.0%, Reihe 4`.

Messung (eigener Lauf, Serieller Monitor):
```
Stufe 2
Stufe 3
Stufe 4
Stufe 0
Stufe 4
Stufe 3
H = 91.0%, Reihe 7
Stufe 2
Stufe 0
H = 91.0%, Reihe 7
H = 91.0%, Reihe 7
H = 91.0%, Reihe 7
H = 90.0%, Reihe 7
H = 90.0%, Reihe 7
H = 90.0%, Reihe 7
H = 89.0%, Reihe 7
H = 89.0%, Reihe 7
H = 88.0%, Reihe 7
Stufe 3
Stufe 0
Stufe 4
Stufe 0
Stufe 3
Stufe 0
Stufe 3
Stufe 0
H = 88.0%, Reihe 7
H = 87.0%, Reihe 7
H = 87.0%, Reihe 7
H = 86.0%, Reihe 7
H = 86.0%, Reihe 7
H = 85.0%, Reihe 7
Stufe 4
H = 85.0%, Reihe 7
Stufe 3
Stufe 2
```
- Auswertung: `Stufe` erscheint nur bei Änderung, `H` alle 3 s. Die Feuchte sinkt von 91 % auf 85 % und bleibt über 77.1 %, daher durchgehend Reihe 7. Die Stufen 2 bis 4 entsprechen Abständen unter 90 cm, Stufe 4 unter 70 cm. Zwischen den Stufen 3 und 4 steht oft `Stufe 0`: das sind einzelne Messungen ohne Echo (`us == 0`), der Balken geht kurz aus.


## IO3: LEDDotMatrix-Feuchtigkeit-Ultraschall-Buzzer
Grundlage:[[#IO2 LEDDotMatrix-Feuchtigkeit-Ultraschall]]

Transfer: claude-sonnet-5-5, kombiniert den Sketch oben mit `melodie.h` (eigene Melodie) und dem Buzzer an D9.

Ziel: Wenn alle LED voll sind. Das heisst die Maximale Nähe erreicht ist des Ultraschall Sensors. Soll einmal die Melodie getriggert werden.
- [x] Hebe die Code Zeile hervor, welche triggert.

### Verdrahtung Buzzer (zusätzlich)
| Von | Nach |
| --- | --- |
| D9 | R1 (1 kΩ), dann Basis (B) von Q1 |
| Emitter (E) von Q1 | GND |
| Collector (C) von Q1 | Buzzer, Minus-Seite |
| Buzzer, Plus-Seite | 5V |
| R2 (1 kΩ) | parallel zum Buzzer |

- D9 ist frei: DHT11 an D2, TRIG D7, ECHO D8, Matrix D51 bis D53. Der Buzzer lag vorher an D8 und kollidierte mit ECHO.
- Alle GND verbinden (Arduino, Transistor, Modul, Sensor).

### Auslöser
- Voll = `bar_level == HALF` (Stufe 4 bei 1 Modul, Abstand unter 40 cm bei `STEP_CM` = 20).
- `reached_full` ist nur beim **Wechsel** auf voll wahr (`new_level == HALF && bar_level != HALF`). Die Melodie startet einmal beim Erreichen, nicht dauernd, solange der Balken voll bleibt.
- `MELODIE_COOLDOWN_MS` = 10 s: Echo-Aussetzer (`Stufe 0` zwischen zwei `Stufe 4`, siehe Messung oben) würden sonst die Melodie neu starten.
- `playMelodie` zeichnet erst nach `draw()`, der volle Balken ist also sichtbar, während die Melodie läuft.
- Konflikt: `playMelodie` blockiert ca. 1.7 s (16 Noten × 108 ms). In dieser Zeit friert die Anzeige ein und `pulseIn` und DHT werden nicht gelesen. Für einen einmaligen Effekt ist das in Ordnung, für Dauerbetrieb müsste die Melodie nicht blockierend mit `millis()` laufen.

```cpp
#include <LedControl.h>
#include "dht_nonblocking.h"
#include "melodie.h"

#define DHT_SENSOR_TYPE DHT_TYPE_11

static const int DHT_SENSOR_PIN = 2;
const int TRIG_PIN = 7;
const int ECHO_PIN = 8;
const int BUZZER_PIN = 9;  // ueber 1 kOhm an die Basis von Q1
const int DIN_PIN = 51;
const int CLK_PIN = 52;
const int CS_PIN = 53;
const int NUM_DEVICES = 1;  // 1 bei einzelnem 8x8-Modul

const float RH_MIN = 40.0;  // unterste Reihe
const float RH_MAX = 80.0;  // oberste Reihe
const int ROWS = 8;

const int START_CM = 100;  // darunter startet der Night Rider
const int STEP_CM = 20;    // pro STEP_cm eine Spalte mehr je Seite
const int COLS = 8 * NUM_DEVICES;
const int HALF = COLS / 2;  // Spalten je Seite der Mitte
const unsigned long DISTANCE_INTERVAL_MS = 100;  // Datenblatt: ueber 60 ms
const unsigned long MELODIE_COOLDOWN_MS = 10000;   // verhindert Neustart durch Echo-Aussetzer

DHT_nonblocking dht_sensor(DHT_SENSOR_PIN, DHT_SENSOR_TYPE);
LedControl lc = LedControl(DIN_PIN, CLK_PIN, CS_PIN, NUM_DEVICES);

int humidity_row = -1;  // -1 = noch keine Feuchte gemessen, keine Linie
int bar_level = 0;      // 0 = aus, 1..HALF = Spalten je Seite

void setup() {
  Serial.begin(9600);
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  delay(200);  // MAX7219 hochfahren lassen
  for (int d = 0; d < NUM_DEVICES; d++) {
    lc.shutdown(d, false);
    lc.setIntensity(d, 2);
    lc.clearDisplay(d);
  }
}

static bool measure_environment(float *temperature, float *humidity) {
  static unsigned long measurement_timestamp = millis();

  if (millis() - measurement_timestamp > 3000ul) {
    if (dht_sensor.measure(temperature, humidity) == true) {
      measurement_timestamp = millis();
      return true;
    }
  }
  return false;
}

int humidity_to_row(float humidity) {
  float step = (RH_MAX - RH_MIN) / (ROWS - 1);  // 40 / 7 = 5.71 %
  int row = (int)((humidity - RH_MIN) / step + 0.5);
  return constrain(row, 0, ROWS - 1);
}

int distance_to_level() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  long us = pulseIn(ECHO_PIN, HIGH, 30000);
  float cm = us * 0.034 / 2;

  if (us == 0 || cm >= START_CM) {
    return 0;
  }
  int steps = (int)((START_CM - cm) / STEP_CM) + 1;
  return constrain(steps, 1, HALF);
}

byte bar_mask(int device, int level) {
  byte mask = 0;
  for (int c = 0; c < 8; c++) {
    int col = 8 * device + c;  // 0..COLS-1, Mitte zwischen HALF-1 und HALF
    if (col >= HALF - level && col < HALF + level) {
      mask |= 0x80 >> c;
    }
  }
  return mask;
}

void draw(int line_row, int level) {
  for (int d = 0; d < NUM_DEVICES; d++) {
    byte mask = bar_mask(d, level);
    for (int r = 0; r < ROWS; r++) {
      // Feuchte-Linie invertiert den Balken, so bleibt sie immer sichtbar
      byte value = (r == line_row) ? (mask ^ 0xFF) : mask;
      lc.setRow(d, r, value);
    }
  }
}

void loop() {
  float temperature;
  float humidity;
  bool changed = false;
  bool reached_full = false;

  if (measure_environment(&temperature, &humidity) == true) {
    humidity_row = humidity_to_row(humidity);
    changed = true;

    Serial.print("H = ");
    Serial.print(humidity, 1);
    Serial.print("%, Reihe ");
    Serial.println(humidity_row);
  }

  static unsigned long distance_timestamp = 0;
  if (millis() - distance_timestamp >= DISTANCE_INTERVAL_MS) {
    distance_timestamp = millis();
    int new_level = distance_to_level();

    if (new_level != bar_level) {
      reached_full = (new_level == HALF && bar_level != HALF);
      bar_level = new_level;
      changed = true;

      Serial.print("Stufe ");
      Serial.println(bar_level);
    }
  }

  if (changed) {
    draw(humidity_row, bar_level);
  }

  // Balken voll (maximale Naehe): Melodie einmal spielen
  static unsigned long melodie_timestamp = 0;
  static bool melodie_played = false;
  // >>> TRIGGER: diese Zeile startet die Melodie
  if (reached_full && (!melodie_played || millis() - melodie_timestamp >= MELODIE_COOLDOWN_MS)) {
    melodie_played = true;
    playMelodie(BUZZER_PIN);  // <<< spielt die Melodie, blockiert ca. 1.7 s
    melodie_timestamp = millis();
  }
}
```
- Ordnerstruktur:
```
~/Arduino/IO3_LEDDotMatrix-Feuchtigkeit-Ultraschall-Buzzer/
├── IO3_LEDDotMatrix-Feuchtigkeit-Ultraschall-Buzzer.ino
├── melodie.h
├── pitches.h
├── dht_nonblocking.h
└── dht_nonblocking.cpp
```
- Erwartung: Wie im Sketch oben. Sobald der Balken die ganze Matrix füllt (Hand unter 40 cm), spielt der Buzzer einmal die eigene Melodie. Frühestens nach 10 s kann sie erneut starten.

# Quellenangabe
1. Handsontec, MAX7219 4-in-1 Dot Matrix Module, Datenblatt https://handsontec.com/dataspecs/module/MAX7219-4-In-1.pdf
2. Eberhard Fahle, LedControl (Bibliothek, v1.0.6) und Dokumentation: https://github.com/wayoda/LedControl, https://wayoda.github.io/LedControl/index.html
3. ELEGOO, Mega 2560 The Most Complete Starter Kit, Tutorial und Code: https://www.elegoo.com/blogs/arduino-projects/elegoo-mega-2560-the-most-complete-starter-kit-tutorial
4. Elecfreaks, HC-SR04 Ultrasonic Ranging Module, Datenblatt, https://www.radiolocman.com/datasheet/pdf.html?di=168043
5. ELEGOO Wiki, 2.11 DHT Temperature and humidity (Beispiel für ESP32, Pin auf Mega angepasst): https://wiki.elegoo.com/en/oshw-getting-started-&-kits/dht11



