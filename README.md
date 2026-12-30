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
| `SmokeTest_Buzzer_Melodie` | Passiver Buzzer, eigene Melodie |
| `IO1_LEDDotMatrix-Feuchtigkeit` | Feuchte als Linie auf der Matrix |
| `IO2_LEDDotMatrix-Feuchtigkeit-Ultraschall` | IO1 plus Abstand als Balken aus der Mitte |
| `IO3_LEDDotMatrix-Feuchtigkeit-Ultraschall-Buzzer` | IO2 plus Melodie, wenn der Balken voll ist |
| `untested/IO4_Mega-Pico-UART_Mega` / `_Pico` | IO3 plus UART zum Pico W: Status auf dem OLED (Taster 1: 1 min ein), Taster 2 schaltet den Buzzer ON/OFF, Melodie bei Feuchte über 80 % statt beim Balken (Pegelwandler nötig) |
| `untested/IO4_Mega-Pico-I2C_Mega` / `_Pico` | wie UART-Variante, aber über I2C: Mega Master (D20/D21), Pico Slave `0x42` an GP6/GP7 (Pegelwandler nötig). Aktuelle Variante |
| `untested/IO6_Mega-Bodenfeuchte-Servo-LCD` | Kapazitiver Bodenfeuchtesensor (analog) als Zeiger auf einem Servo (0 bis 100 % = 0 bis 180°) und auf dem LCD1602. Taster schaltet auf ein Poti um, das die Feuchte simuliert. Eigenständig, mit Wokwi-Simulation |

Die IO-Projekte bauen aufeinander auf (IO1, dann IO2, dann IO3), IO6 ist eigenständig. In `untested/` liegen Sketches, die nur kompiliert, aber noch nicht aufgebaut oder getestet wurden (IO4). IO6 liegt noch dort, ist aber aufgebaut und läuft.

### Raspberry Pi Pico W

| Ordner | Inhalt |
| ------ | ------ |
| `SmokeTest_PicoW_OLED` | SSD1327 mit Adafruit-Bibliothek, Graustufen, Chip-Temperatur |
| `PicoW_Pferd` | Animation: Pferd beim Trinken (`horse.h` im selben Ordner) |
| `PicoW_Loki` | Ausblick: sendet die Chip-Temperatur an Grafana Alloy |
| `IO5_PicoW-Feuchtigkeit-OLED-Buzzer-Alloy` | Alles auf dem Pico W ohne Mega: kapazitiver Bodenfeuchtesensor (analog), OLED, Buzzer-Melodie bei Bodenfeuchte unter 25 % (zu trocken), Senden an Alloy. Taster 1 OLED ein/aus, Taster 2 Buzzer ON/OFF. Ausbaustufe: HC-SR04 schaltet ein Licht in Home Assistant (nur Prototyp-Variablen). Noch nicht aufgebaut |

## Pins

### Mega 2560

| Pin | Bauteil |
| --- | ------- |
| D2 | DHT11, DATA |
| D7 / D8 | HC-SR04, TRIG / ECHO |
| D9 | Buzzer, über 1 kΩ an die Basis eines NPN-Transistors (2N2222A) |
| D51 / D52 / D53 | MAX7219, DIN / CLK / CS |
| D18 / D19 | Serial1 TX / RX zum RP2040 (über Pegelwandler 5 V ↔ 3.3 V) |

IO6 (eigener Aufbau auf einem Prototype Shield, wie gelötet):

| Pin | Bauteil |
| --- | ------- |
| A8 / A1 | Bodenfeuchtesensor, AOUT / Simulations-Poti |
| D10 | Taster SENSOR / POTI, gegen GND, `INPUT_PULLUP` |
| D4 | Servo, Signal |
| D35 / D31 / D23 / D27 / D45 / D49 | LCD1602, RS / E / D4 / D5 / D6 / D7 |

### Pico W

| Pin | OLED SSD1327 (STEMMA-QT-Kabel) |
| --- | ------------------------------ |
| 3V3(OUT), Pin 36 | VIN, rot |
| GND, Pin 38 | GND, schwarz |
| GP4, Pin 6 | Data (SDA), blau |
| GP5, Pin 7 | Clk (SCL), gelb |

| GP14 / GP15 | Taster 1 (OLED 1 min ein) / Taster 2 (Buzzer ON/OFF), gegen GND, `INPUT_PULLUP` |
| GP0 / GP1 | nur UART-Variante: TX / RX zum Mega (über Pegelwandler) |
| GP6 / GP7 | I2C-Variante: SDA / SCL zum Mega D20 / D21 (über Pegelwandler) |

IO5 (alles auf dem Pico W):

| Pin | Bauteil |
| --- | ------- |
| GP26, Pin 31 (A0) | Bodenfeuchtesensor, AOUT (VCC 3V3) |
| GP9, Pin 12 | Buzzer, über 1 kΩ an die Basis von Q1 (Buzzer an VBUS, Pin 40) |
| GP4 / GP5, Pin 6 / 7 | OLED, SDA / SCL |
| GP14 / GP15, Pin 19 / 20 | Taster 1 (OLED ein/aus) / Taster 2 (Buzzer ON/OFF) |
| GP6 / GP7, Pin 9 / 10 | Ausbaustufe: HC-SR04 TRIG / ECHO (ECHO über Teiler 1 kΩ / 2 kΩ), nur als Variablen im Sketch |

Die GPIOs des Pico W vertragen keine 5 V.

## Voraussetzungen

### Mega 2560

- Arduino IDE, Board: Arduino Mega or Mega 2560, Processor ATmega2560, Baudrate im Seriellen Monitor 9600.
- Bibliothek `LedControl` von Eberhard Fahle (v1.0.6), Library Manager. Sie liegt in `libraries/` und ist nicht im Repo.
- IO6: Bibliotheken `Servo` und `LiquidCrystal`, Library Manager.
- `dht_nonblocking.h` und `dht_nonblocking.cpp` (ELEGOO) liegen als Kopie in jedem Sketch-Ordner, der den DHT11 nutzt. Das ist nötig, weil Arduino nur Dateien im Sketch-Ordner findet.
- `pitches.h` und `melodie.h` liegen ebenfalls als Kopie in den Buzzer-Sketches.

### Pico W

- Boards Manager: `Raspberry Pi Pico/RP2040` (Earle F. Philhower), zusätzliche URL `https://github.com/earlephilhower/arduino-pico/releases/download/global/package_rp2040_index.json`. Board: Raspberry Pi Pico W.
- Bibliothek `Adafruit SSD1327` samt `Adafruit GFX` und `Adafruit BusIO`, Library Manager.
- Serieller Monitor 115200.
- `PicoW_Loki` und IO5: eigene `secrets.h` mit `WIFI_SSID`, `WIFI_PASS` und `ALLOY_URL` anlegen. Sie steht in `.gitignore`.
- Der Sketch bleibt im Flash und startet beim Einstecken ohne BOOTSEL.
- Upload scheitert mit `No drive to deploy`: Port des Pico wählen, oder BOOTSEL halten, einstecken, erneut hochladen.
