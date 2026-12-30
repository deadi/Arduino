# IO6: Bodenfeuchte als Zeiger

Ein Arduino Mega 2560 misst die Bodenfeuchte (kapazitiver Sensor v1.2, analog) und zeigt sie mit einem Hebel auf einem Servo und auf einem LCD1602 an. Der Sketch ist in einer Emulation geprüft. Die Schaltung ist auf ein Mega Prototype Shield v3 gelötet und läuft, der Sensor ist kalibriert (30.12.2026).

## Funktion

- **Hebel:** 0 % bis 100 % entspricht 0° bis 180°, im Uhrzeigersinn mit Blick auf die Achse.
- **Taster:** Standard ist `SENSOR`. Ein Druck schaltet auf `POTI` (das Poti simuliert die Feuchte), ein weiterer zurück.
- **LCD:** Zeile 1 zeigt Modus und Feuchte, Zeile 2 Rohwert und aktuelle Hebelstellung.

```
SENSOR      50 %
Roh  336     90°
```

## Verdrahtung

![Verdrahtung IO6](bestueckungsplan.png)

Massgebend ist `diagram.json`, das Bild ist daraus erzeugt. Wokwi hat keinen Bodenfeuchtesensor, darum steht das rechte untere Poti (`potSoil`) für ihn.

| Mega 2560 | Bauteil |
| --------- | ------- |
| A8 | Bodenfeuchtesensor AOUT (VCC an 5V, GND an GND) |
| A1 | Simulations-Poti 10 kΩ, Schleifer (Enden an 5V und GND) |
| D4 | Servo Signal (VCC an 5V, GND an GND) |
| D10 | Taster gegen GND, `INPUT_PULLUP` |
| D35 / D31 | LCD RS / E |
| D23 / D27 / D45 / D49 | LCD D4 / D5 / D6 / D7 |
| 5V | LCD VDD, LCD A über 220 Ω |
| GND | LCD VSS, RW, K |
| – | LCD V0: Schleifer des Kontrast-Potis 10 kΩ (Enden an 5V und GND) |

5V und GND gehen auf dem Shield von Bauteil zu Bauteil weiter (siehe Lötplan), auf einem Steckbrett über die Schienen.

**Servo an 5V des Mega:** Der Servo zieht beim Anlaufen Stromspitzen. Der Sketch bewegt ihn darum in Schritten von 1°. Zusätzlich sitzt ein Elko (100 µF, Polung beachten) nahe am Servo zwischen 5V und GND. Startet der Mega neu oder flackert das LCD, braucht der Servo eine eigene 5-V-Versorgung mit gemeinsamem GND.

## Lötplan (Mega Prototype Shield v3)

![Lötplan IO6](loetplan.svg)

Der Plan zeigt den gebauten Stand, Blick von oben (S = Spalte, Z = Zeile). Die Drähte liegen auf der Unterseite, von dort gesehen ist alles gespiegelt. Die Rasterlöcher sind nicht verbunden, nur die Doppelreihe rechts führt zu den Pins (D22 bis D53, GND, 5V). Kreuzende Drähte sind isoliert und nicht verbunden.

| Nr. | Von | Nach |
| --- | --- | ---- |
| 1 | GND, Doppelreihe rechts | Simulations-Poti, Ende S9/Z11 |
| 2 | Simulations-Poti S9/Z11 (GND) | Kontrast-Poti, Ende S2/Z15 |
| 3 | Simulations-Poti S9/Z11 (GND) | Taster S5/Z4 |
| 4 | Simulations-Poti S9/Z11 (GND) | Sensor-Stecker GND S19/Z4 |
| 5 | Sensor-Stecker GND S19/Z4 | Servo-Stecker GND S14/Z4 |
| 6 | 5V, Doppelreihe rechts unten | Simulations-Poti, Ende S11/Z11 |
| 7 | Simulations-Poti S11/Z11 (5V) | Kontrast-Poti, Ende S4/Z15 |
| 8 | Kontrast-Poti S4/Z15 (5V) | Sensor-Stecker 5V S20/Z4 |
| 9 | Sensor-Stecker 5V S20/Z4 | 220 Ω, S26/Z5 (anderes Ende S31/Z5 mit S32/Z5 verbunden, dort LCD A) |
| 10 | Sensor-Stecker 5V S20/Z4 | Servo-Stecker 5V S15/Z4 |
| 11 | Servo-Stecker SIG S16/Z4 | D4 |
| 12 | Sensor-Stecker AOUT S21/Z4 | A8 |
| 13 | Taster S5/Z2 | D10 |
| 14 | Simulations-Poti, Schleifer S10/Z7 | A1 |
| 15 | Kontrast-Poti, Schleifer S3/Z11 | S32/Z12, dort LCD V0 |

Elko: Minus S14/Z7 an Servo-GND, Plus S15/Z7 an Servo-5V.

LCD-Kabel, zwei 6er-Stecker. Massgebend ist die Pin-Nummer auf dem LCD, die Farben gelten für dieses Kabel:

| LCD-Pin | Farbe | Ziel |
| ------- | ----- | ---- |
| 1 VSS | grün | GND |
| 2 VDD | blau | 5V |
| 3 V0 | violett | S32/Z12 |
| 4 RS | grau | D35 |
| 5 RW | weiss | GND |
| 6 E | schwarz | D31 |
| 7 bis 10 | – | frei |
| 11 D4 | gelb | D23 |
| 12 D5 | grün | D27 |
| 13 D6 | braun | D45 |
| 14 D7 | rot | D49 |
| 15 A | orange | S32/Z5 (über 220 Ω an 5V) |
| 16 K | gelb | GND (von unten angelötet) |

**Vor dem Einstecken nach Lötarbeiten** (Shield nicht auf dem Mega) mit dem Multimeter prüfen: kein Durchgang zwischen 5V und GND, Durchgang von D23, D27, D31, D35, D45 und D49 zu den LCD-Pins. Die freien Drahtenden unten kürzen und die USB-Buchse des Mega mit Isolierband abdecken.

## In Betrieb nehmen

1. **Kalibrieren:** Im Modus `SENSOR` den Rohwert ablesen, zuerst in der Luft, dann im Wasser bis zur Markierung. Die Werte als `SOIL_DRY_RAW` und `SOIL_WET_RAW` eintragen. Gemessen am 30.12.2026: trocken 459, nass 214. Bei einem anderen Sensor neu messen.
2. **Drehrichtung:** Läuft der Hebel gegen den Uhrzeigersinn, `SERVO_REVERSED` auf `false` setzen.
3. **Endanschläge:** Brummt der Servo bei 0 % oder 100 %, `SERVO_MIN_US` und `SERVO_MAX_US` enger setzen. Erreicht er keine 180°, vorsichtig erweitern.

## Simulation mit Wokwi (VS Code)

1. Einmalig: Erweiterung `Wokwi Simulator` installieren, dann `F1`, `Wokwi: Request a new License` (kostenloses Konto nötig).
2. Im Hauptordner des Repos bauen. `-DWOKWI` ist nötig, weil der Servo in Wokwi andersherum dreht als übliche Modellbau-Servos:

   ```bash
   ARDUINO_DIRECTORIES_USER="$PWD" arduino-cli compile -b arduino:avr:mega --build-property compiler.cpp.extra_flags=-DWOKWI --output-dir untested/IO6_Mega-Bodenfeuchte-Servo-LCD/build untested/IO6_Mega-Bodenfeuchte-Servo-LCD
   ```
3. Diesen Ordner in VS Code öffnen, `F1`, `Wokwi: Start Simulator`.

Für den echten Mega in der Arduino IDE hochladen (ohne `-DWOKWI`).

## Dateien

| Datei | Inhalt |
| ----- | ------ |
| `IO6_Mega-Bodenfeuchte-Servo-LCD.ino` | Sketch |
| `diagram.json` | Schaltung für Wokwi |
| `wokwi.toml` | Pfad zur gebauten Firmware |
| `bestueckungsplan.png` | Bild der Schaltung |
| `loetplan.svg` | Lötplan für das Shield, wie gebaut |
