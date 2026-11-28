# Arduino: Modularbeit Hardwarenahe Programmierung

Sketches für das Modul CS1 Hardwarenahe Programmierung auf dem ELEGOO Mega 2560 (Arduino-Mega-2560-kompatibel). Dokumentation, Verdrahtung und Messungen stehen in der Obsidian-Note `modularbeit_hw_prog`.

## Struktur

Ein Sketch ist ein Ordner. Der Ordnername entspricht dem Namen der `.ino`, pro Ordner gibt es genau eine `.ino`.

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

## Pins (Mega 2560)

| Pin | Bauteil |
| --- | ------- |
| D2 | DHT11, DATA |
| D7 / D8 | HC-SR04, TRIG / ECHO |
| D9 | Buzzer, über 1 kΩ an die Basis eines NPN-Transistors (2N2222A) |
| D51 / D52 / D53 | MAX7219, DIN / CLK / CS |

## Voraussetzungen

- Arduino IDE, Board: Arduino Mega or Mega 2560, Processor ATmega2560, Baudrate im Seriellen Monitor 9600.
- Bibliothek `LedControl` von Eberhard Fahle (v1.0.6), Library Manager. Sie liegt in `libraries/` und ist nicht im Repo.
- `dht_nonblocking.h` und `dht_nonblocking.cpp` (ELEGOO) liegen als Kopie in jedem Sketch-Ordner, der den DHT11 nutzt. Das ist nötig, weil Arduino nur Dateien im Sketch-Ordner findet.
- `pitches.h` und `mario.h` liegen ebenfalls als Kopie in den Buzzer-Sketches.
