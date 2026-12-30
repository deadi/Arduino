# IO6: Bodenfeuchte als Zeiger

Ein Arduino Mega 2560 misst die Bodenfeuchte (kapazitiver Sensor v1.2, analog) und zeigt sie mit einem Hebel auf einem Servo und auf einem LCD1602 an. Der Sketch ist in einer Emulation geprüft. Die Schaltung ist aufgebaut, das LCD läuft und der Sensor ist kalibriert (30.12.2026). Servo und Taster sind am Aufbau noch nicht bestätigt.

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

Massgebend ist `diagram.json`, das Bild ist daraus erzeugt. Wokwi hat keinen Bodenfeuchtesensor, darum steht das linke untere Poti (`potSoil`) für ihn.

| Mega 2560 | Bauteil |
| --------- | ------- |
| A0 | Bodenfeuchtesensor AOUT (VCC an 5V, GND an GND) |
| A1 | Simulations-Poti 10 kΩ, Schleifer (Enden an 5V und GND) |
| D7 | Taster gegen GND, `INPUT_PULLUP` |
| D9 | Servo Signal (VCC an 5V, GND an GND) |
| D12 / D11 | LCD RS / E |
| D5 / D4 / D3 / D2 | LCD D4 / D5 / D6 / D7 |
| 5V | LCD VDD, LCD A über 220 Ω |
| GND | LCD VSS, RW, K |
| – | LCD V0: Schleifer des Kontrast-Potis 10 kΩ (Enden an 5V und GND) |

5V und GND über die Schienen des Steckbretts verteilen.

**Servo an 5V des Mega:** Der Servo zieht beim Anlaufen Stromspitzen. Der Sketch bewegt ihn darum in Schritten von 1°. Zusätzlich einen Elko (100 bis 470 µF, Polung beachten) nahe am Servo zwischen 5V und GND setzen. Startet der Mega neu oder flackert das LCD, braucht der Servo eine eigene 5-V-Versorgung mit gemeinsamem GND.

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
