# Arduino: Modularbeit Hardwarenahe Programmierung

Sketches für das Modul CS1 Hardwarenahe Programmierung. Dokumentation, Verdrahtung und Messungen stehen in den Obsidian-Notes [modularbeit_hw_prog](docs/modularbeit_hw_prog.md) (Mega 2560) und [picow_oled](docs/picow_oled.md) (Pico W). Die Dateien in `docs/` sind Kopien aus dem Obsidian-Vault, Änderungen erfolgen dort. Obsidian-Links `[[...]]` funktionieren ausserhalb des Vaults nicht.

## Struktur

Ein Sketch ist ein Ordner. Der Ordnername entspricht dem Namen der `.ino`, pro Ordner gibt es genau eine `.ino`.

### ELEGOO Mega 2560

| Ordner | Inhalt |
| ------ | ------ |
| `SmokeTest_LEDDotMatrix` | MAX7219-Dot-Matrix, alle LEDs, Zeilen, Spalten |
| `SmokeTest_Ultraschall` | HC-SR04, Abstand in cm |
| `SmokeTest_DHT11` | DHT11, Temperatur und Feuchte |
| `SmokeTest_Buzzer_Tonleiter` | Passiver Buzzer, Tonleiter |
| `SmokeTest_Buzzer_Mario` | Passiver Buzzer, Mario-Anfangssequenz, Knight Rider |
| `IO1_LEDDotMatrix-Feuchtigkeit` | Feuchte als Linie auf der Matrix |
| `IO2_LEDDotMatrix-Feuchtigkeit-Ultraschall` | IO1 plus Abstand als Balken aus der Mitte |
| `IO3_LEDDotMatrix-Feuchtigkeit-Ultraschall-Buzzer` | IO2 plus Mario-Thema, wenn der Balken voll ist |

Die IO-Projekte bauen aufeinander auf (IO1, dann IO2, dann IO3).

### Raspberry Pi Pico W

| Ordner | Inhalt |
| ------ | ------ |
| `SmokeTest_PicoW_OLED` | SSD1327 mit Adafruit-Bibliothek, Graustufen, Chip-Temperatur |
| `PicoW_Pferd` | Animation: Pferd beim Trinken (`horse.h` im selben Ordner) |
| `PicoW_Loki` | Ausblick: sendet die Chip-Temperatur an Grafana Alloy |

## Pins

### Mega 2560

| Pin | Bauteil |
| --- | ------- |
| D2 | DHT11, DATA |
| D7 / D8 | HC-SR04, TRIG / ECHO |
| D9 | Buzzer, über 1 kΩ an die Basis eines NPN-Transistors (2N2222A) |
| D51 / D52 / D53 | MAX7219, DIN / CLK / CS |

### Pico W

| Pin | OLED SSD1327 (STEMMA-QT-Kabel) |
| --- | ------------------------------ |
| 3V3(OUT), Pin 36 | VIN, rot |
| GND, Pin 38 | GND, schwarz |
| GP4, Pin 6 | Data (SDA), blau |
| GP5, Pin 7 | Clk (SCL), gelb |

Die GPIOs des Pico W vertragen keine 5 V.

## Voraussetzungen

### Mega 2560

- Arduino IDE, Board: Arduino Mega or Mega 2560, Processor ATmega2560, Baudrate im Seriellen Monitor 9600.
- Bibliothek `LedControl` von Eberhard Fahle (v1.0.6), Library Manager. Sie liegt in `libraries/` und ist nicht im Repo.
- `dht_nonblocking.h` und `dht_nonblocking.cpp` (ELEGOO) liegen als Kopie in jedem Sketch-Ordner, der den DHT11 nutzt. Das ist nötig, weil Arduino nur Dateien im Sketch-Ordner findet.
- `pitches.h` und `mario.h` liegen ebenfalls als Kopie in den Buzzer-Sketches.

### Pico W

- Boards Manager: `Raspberry Pi Pico/RP2040` (Earle F. Philhower), zusätzliche URL `https://github.com/earlephilhower/arduino-pico/releases/download/global/package_rp2040_index.json`. Board: Raspberry Pi Pico W.
- Bibliothek `Adafruit SSD1327` samt `Adafruit GFX` und `Adafruit BusIO`, Library Manager.
- Serieller Monitor 115200.
- `PicoW_Loki`: eigene `secrets.h` mit `WIFI_SSID`, `WIFI_PASS` und `ALLOY_URL` anlegen. Sie steht in `.gitignore`.
- Der Sketch bleibt im Flash und startet beim Einstecken ohne BOOTSEL.
- Upload scheitert mit `No drive to deploy`: Port des Pico wählen, oder BOOTSEL halten, einstecken, erneut hochladen.
