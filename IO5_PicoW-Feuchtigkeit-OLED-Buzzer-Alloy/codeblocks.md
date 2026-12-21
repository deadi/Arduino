# IO5: Code in Blöcken

Beschreibt `IO5_PicoW-Feuchtigkeit-OLED-Buzzer-Alloy.ino` Block für Block. Zahlen in eckigen Klammern, zum Beispiel [2], verweisen auf die nummerierte Liste "Quellen" in der [README](README.md#quellen). Dort stehen alle Quellen und Folien. Folien sind ebenfalls Quellen und stehen in derselben Liste.

Der Sketch ist nicht aufgebaut und nicht getestet.

## 1. Pins und Konstanten

```cpp
const int SOIL_HUMIDITY_PIN = 26;
const int BUZZER_PIN = 9;
const int BUTTON_OLED_PIN = 14;
const int BUTTON_BUZZER_PIN = 15;
const uint8_t OLED_ADDR = 0x3D;
const int SOIL_DRY_RAW = 2750;   // in der Luft gemessen
const int SOIL_WET_RAW = 1298;   // im Wasser gemessen (1297 bis 1300)
const float MOISTURE_DRY_ALARM_PCT = 25.0;
const float MOISTURE_HYSTERESIS_PCT = 5.0;
```

- Alle Pins und Schwellen stehen oben, damit Verdrahtung und Code zusammenpassen.
- Die GP-Nummern und die physischen Pin-Nummern stammen aus dem Pinout-Diagramm [1]. Es liegt als `pinout.png` in der README.
- Die GPIOs laufen fest mit 3.3 V [2], Eingänge vertragen höchstens ca. 3.8 V [3].
- Die OLED-Adresse ist `0x3D`, solange der A0-Jumper offen ist [4].
- Der Sensor hängt an 3V3, weil ADC-Pins höchstens IOVDD + 0.3 V vertragen [2] und das Angebot keine Ausgangsspannung nennt [5].
- GP26 ist der Analogeingang A0 [6].
- `SOIL_DRY_RAW` (Luft, 2750) und `SOIL_WET_RAW` (Wasser, 1297 bis 1300) sind gemessen. Die ersten Messwerte waren ungültig (GND abgesteckt).
- Die Schwelle "zu trocken" unter 25 % und die Hysterese 5 % habe ich gewählt. Bei 25 % ist der Rohwert etwa 2387, wieder bereit ab 30 % (Rohwert etwa 2314).

## 2. Prototyp: HC-SR04 und Licht

```cpp
const int TRIG_PIN = 6;
const int ECHO_PIN = 7;
const int TRIGGER_DISTANCE_CM = 50;
const unsigned long LIGHT_ON_MS = 60UL * 1000UL;  // Test, echt 30 min
bool light_on = false;
unsigned long light_on_since = 0;
```

- Nur Variablen, noch keine Logik und kein `pinMode`.
- Der Sensor braucht 5 V Versorgung [7]. ECHO muss über den Teiler 1 kΩ / 2 kΩ an GP7, sonst liegen 5 V am Pico, mehr als die ca. 3.8 V, die er verträgt [3].
- Entfernung aus der Laufzeit: µs / 58 = cm [7].
- Das Licht würde über die REST-API von Home Assistant geschaltet: `POST /api/services/light/turn_on` mit Bearer-Token [8]. Die Aktionen `light.turn_on` und `light.turn_off` stehen in [9]. Das Feld `entity_id` im Body ist nicht aus diesen Quellen geprüft.

Folien:
- [10] *Reihenschaltung von Widerständen* (der Teiler ist eine Reihenschaltung), F. 26, `HWNP_LE2_Einfuehrung_Elektro.pdf`.

## 3. Taster mit Entprellung

```cpp
pinMode(BUTTON_OLED_PIN, INPUT_PULLUP);

bool button_pressed(Button &b) {
  bool raw = digitalRead(b.pin);
  if (raw != b.last_raw) {
    b.last_raw = raw;
    b.changed_at = millis();
  }
  if (millis() - b.changed_at >= DEBOUNCE_MS && raw != b.stable) {
    b.stable = raw;
    return b.stable == LOW;
  }
  return false;
}
```

- Beide Taster sind Schliesser [11]: offen im Ruhezustand, geschlossen beim Drücken. `INPUT_PULLUP` schaltet den Widerstand im Pico ein, der Taster liegt nur gegen GND. Offen liest der Pin `HIGH`, gedrückt `LOW`.
- **Hardware-Entprellung (optional):** 100 nF parallel zum Taster und 1 kΩ in Reihe. Der interne Pull-up (50 bis 80 kΩ [3]) genügt, ein externer Widerstand ist nicht nötig. Beim Loslassen lädt sich der Kondensator über den Pull-up auf, t = 0.93 · RPU · C = 4.7 bis 7.4 ms. Die Rechnung steht als Kommentar im Sketch, das Prinzip auf der Folie [12].
- Die Funktion meldet einen Druck genau einmal, wenn das Signal seit 50 ms (`DEBOUNCE_MS`) unverändert ist. Sie blockiert nicht.

**Warum braucht der Pico keinen Widerstand und keine Hardware-Entprellung?**
1. **Kein externer Widerstand:** Ein Eingang, der nur über einen offenen Taster hängt, würde schweben und Rauschen lesen. Dafür braucht es einen Pull-up [13]. Der Pico hat ihn schon im Pin (50 bis 80 kΩ), `INPUT_PULLUP` schaltet ihn ein [3]. Gedrückt fliesst nur 3.3 V / 50 kΩ = 66 µA, offen nichts. Ein Schutzwiderstand ist auch nicht nötig, weil der Pin ein Eingang ist.
2. **Keine Hardware-Entprellung:** Beim Drücken prellt der Kontakt und erzeugt mehrere Flanken [11]. Die Software fängt das ab: Ein Wechsel zählt erst, wenn das Signal 50 ms stabil ist [14] [15]. Das kostet kein Bauteil. Die Verzögerung von 50 ms merkt man beim Bedienen von OLED und Buzzer nicht. Ein Kondensator [12] würde dasselbe zusätzlich tun und ist deshalb doppelt.
3. **Schmitt-Trigger im Pin:** Die Eingänge des RP2040 haben standardmässig einen Schmitt-Trigger mit 0.2 V Hysterese [3]. Langsame oder verrauschte Flanken ergeben darum keine Mehrfachsignale.
4. **Wann doch extern:** Bei langen Leitungen oder Störungen helfen ein 10-kΩ-Pull-up oder 100 nF parallel zum Taster. Die Rechnung steht als Kommentar im Sketch. Hier im Gehäuse mit kurzen Kabeln ist das nicht nötig.
5. **Annahme:** Die Prellzeit des Tasters habe ich nicht gemessen. Üblich sind einige Millisekunden, das ist aus meinem Wissen und kein Messwert.

Folien:
- [13] *Digitaler Eingang - Integrierter Pull Up Widerstand*, F. 7, `HWNP_LE2_Digital_Analog_Eingaenge.pdf`.
- [11] *Schalter prellen, was tun?* (Schalter Schliesser), F. 9, `HWNP_LE2_Digital_Analog_Eingaenge.pdf`.
- [12] *Abhilfe mit einer Hardware-Schaltung* (Kondensator), F. 10, `HWNP_LE2_Digital_Analog_Eingaenge.pdf`.
- [14] *Software-Entprellung mit einem Sketch*, F. 15, `HWNP_LE2_Digital_Analog_Eingaenge.pdf`.
- [15] *Abhilfe mit einem Sketch* (Prellzeit 50 ms), F. 25, `HWNP_LE2_Digital_Analog_Eingaenge.pdf`.

## 4. Bodenfeuchte lesen

```cpp
analogReadResolution(12);

int read_soil_raw() {
  long sum = 0;
  for (int i = 0; i < SOIL_SAMPLES; i++) { sum += analogRead(SOIL_HUMIDITY_PIN); }
  return sum / SOIL_SAMPLES;
}

float raw_to_percent(int raw) {
  float pct = (SOIL_DRY_RAW - raw) * 100.0 / (SOIL_DRY_RAW - SOIL_WET_RAW);
  return constrain(pct, 0.0, 100.0);
}
```

- Der Pico hat einen 12-Bit-ADC (0 bis 4095). Ohne `analogReadResolution(12)` liefert `analogRead` nur 10 Bit (0 bis 1023) [6].
- Bei diesem Sensor sinkt der Rohwert mit der Nässe (trocken 2750, nass 1298). Bei anderen Sensoren steigt er. Die Formel hat `SOIL_DRY_RAW - SOIL_WET_RAW` im Nenner, das wird dann negativ, und das Ergebnis stimmt trotzdem: 0 % trocken, 100 % nass.
- Der Mittelwert aus 16 Messungen glättet das Rauschen.
- `constrain` hält das Ergebnis zwischen 0 und 100 %, auch wenn der Rohwert ausserhalb der Kalibrierung liegt.
- Die Umrechnung ist linear. Das ist eine Näherung, die Kennlinie des Sensors habe ich nicht geprüft.

Folien: keine passende Folie zum ADC in den HWNP-Folien gefunden.

## 5. Melodie ohne `delay()`

```cpp
void melody_update() {
  if (!melody_playing || millis() < melody_next_at) { return; }
  int duration = 1000 / melodieTempo[melody_index];
  if (melodie[melody_index] != NOTE_REST) {
    tone(BUZZER_PIN, melodie[melody_index], duration);
  }
  melody_next_at = millis() + duration * 1.3;
  melody_index++;
}
```

- Jeder Durchlauf von `loop()` prüft, ob die nächste Note dran ist. Dadurch bleiben Taster und OLED während der Melodie bedienbar.
- Die Melodie startet einmal, wenn die Bodenfeuchte unter 25 % fällt (zu trocken, giessen). Erst über 30 % ist sie wieder bereit (Hysterese). Beim Start in der Luft (0 %) spielt sie sofort.
- `tone` und `noTone` gibt es im arduino-pico-Core [16].
- `melodie.h` und `pitches.h` sind die Melodie aus IO3.

Folien:
- [17] *Zeit* (`millis()`), F. 19, `HWNP_LE4_Einfuehrung C.pdf`.
- [18] *Callback Methode* ("darf das Programm nicht blockieren, kein delay()"), F. 21, `HWNP_LE6_Einfuehrung C++.pdf`.

## 6. Buzzer über Transistor

```cpp
pinMode(BUZZER_PIN, OUTPUT);   // GP9 -> 1 kOhm -> Basis von Q1
tone(BUZZER_PIN, note, duration);
```

- Der Pin schaltet nur die Basis von Q1 (2N2222A). Den Buzzer-Strom liefert VBUS über den Kollektor.
- R1 (1 kΩ) begrenzt den Basisstrom, R2 (1 kΩ) liegt parallel zum Buzzer. Es ist ein passiver Buzzer, deshalb `tone()` mit einer Frequenz.

Folien:
- [19] *Funktionsweise Transistor als Schalter*, F. 26 und F. 27, `HWNP_LE3_Einfuehrung_Elektro.pdf`.
- [20] *Anwendungsbeispiel: Transistor als Schalter* (Basisstrom), F. 28, `HWNP_LE3_Einfuehrung_Elektro.pdf`.
- [21] *Variante passiver Buzzer*, F. 2, `HWNP_LE3_Projekt.pdf`.

## 7. OLED

```cpp
Wire.setSDA(4);
Wire.setSCL(5);
while (!display.begin(OLED_ADDR)) { delay(1000); }
display.oled_command(on ? SSD1327_DISPLAYON : SSD1327_DISPLAYOFF);
```

- Pins (GP4, GP5), Adresse `0x3D`, 1 MHz Takt und 500 ms Anlaufzeit sind dieselben wie im erfolgreichen `SmokeTest_PicoW_OLED`.
- Das OLED hängt am I2C-Bus: zwei Leitungen, `SDA` und `SCL`, ein Master (Pico) und das OLED als Slave mit Adresse.
- `Wire.setSDA` und `Wire.setSCL` legen die Pins des Pico fest [22].
- Die Schleife wiederholt `begin()`, statt bei fehlendem OLED zu hängen.
- Taster 1 schaltet das Display mit `oled_command` aus und ein, die Daten im Speicher bleiben dabei erhalten.
- Bibliothek: Adafruit SSD1327 [23]. Das Display-Board hat Pegelwandler und Regler, die Logik darf 3 V oder 5 V sein [24].

Folien:
- [25] *I2C - Inter Integrated Chip (Bus)* (ein Master, mehrere Slaves), F. 7, `HWNP_LE5_IO-Busse.pdf`.
- [26] *I2C Signale* (Geräteadresse, 2 Drähte SDA und SCL), F. 8 und F. 9, `HWNP_LE5_IO-Busse.pdf`.
- [27] *Bibliothek Wire.h*, F. 17, `HWNP_LE5_Projekt.pdf`.

## 8. Senden an Alloy

```cpp
String line = "moisture=" + String(moisture, 1) + " raw=" + String(soil_raw)
              + " buzzer=" + String(buzzer_enabled ? 1 : 0);
HTTPClient http;
http.setTimeout(2000);
http.begin(ALLOY_URL);
http.addHeader("Content-Type", "text/plain");
last_http = http.POST(line);
```

- Alle 10 s geht eine Textzeile per HTTP POST an Alloy. Der HTTP-Client ist Teil des arduino-pico-Cores [16]. Alloy nimmt am Endpunkt `/loki/api/v1/raw` Zeilen im Body an und vergibt den Zeitstempel selbst [28].
- `HTTP 204` bedeutet Erfolg.
- Das Zeilenformat `key=value` ist meine Wahl. Die Zeile kommt in Loki an und ist in Grafana lesbar (geprüft am 21.12.2026). Das Parsen mit `| logfmt` im Block 11 ist noch nicht geprüft.
- `WiFi.beginNoBlock` im `setup()` verbindet im Hintergrund, `WiFi.begin` blockiert bis zur Verbindung. Die Doku [29] erwähnt das nur indirekt, `beginNoBlock` habe ich in `WiFiClass.h` des installierten Cores gefunden.
- Der POST blockiert höchstens 2 s (`setTimeout`).
- Zugangsdaten stehen in `secrets.h` (nicht im Git).

Folien: keine passende Folie zu WLAN und HTTP in den HWNP-Folien gefunden.

## 9. `loop()`: alles mit `millis()`

```cpp
if (millis() - soil_timestamp >= SOIL_INTERVAL_MS) { ... }
if (button_pressed(button_oled)) { oled_set(!oled_on); }
melody_update();
if (millis() - send_timestamp >= SEND_INTERVAL_MS) { send_to_alloy(); }
if (oled_on && (redraw || millis() - draw_timestamp >= 1000)) { draw_oled(); }
```

- Jede Aufgabe hat einen eigenen Zeitstempel, `loop()` wartet nie (kein `delay()` im Normalbetrieb).
- Ausnahme: Der Alloy-POST blockiert bis 2 s.

Folien:
- [30] *Sketch* (`setup` einmal, `loop` wiederholt), F. 16, `HWNP_LE4_Einfuehrung C.pdf`.
- [17] *Zeit* (`millis()`), F. 19, `HWNP_LE4_Einfuehrung C.pdf`.
- [31] *Arduino Programmstruktur*, F. 26, `HWNP_LE1_Einfuehrung_Arduino.pdf`.

## 10. Einrichten: Board und Bibliotheken

- Boards Manager: `Raspberry Pi Pico/RP2040` (Earle F. Philhower), die URL steht in der Installationsanleitung [32]. Board: `Raspberry Pi Pico W`.
- Der erste Upload braucht BOOTSEL: Taste halten, einstecken [32].
- Bibliotheken über den Library Manager: `Adafruit SSD1327`, `Adafruit GFX`, `Adafruit BusIO` (siehe Block 7). Für den Bodenfeuchtesensor ist keine Bibliothek nötig, `analogRead` gehört zum Core (Block 4).
- `secrets.h` mit WLAN und Alloy-URL anlegen (Block 8). Die Datei steht in `.gitignore`.

Folien:
- [33] *Neue Boards installieren (Board Manager)*, F. 24, `HWNP_LE1_Einfuehrung_Arduino.pdf`.

## 11. Alloy und Grafana

```alloy
loki.source.api "picow" {
  http {
    listen_address = "0.0.0.0"
    listen_port    = 9999
  }
  labels     = { job = "picow", platform = "iot" }
  forward_to = [loki.write.default.receiver]
}
```

- Die Komponente nimmt die POST-Zeilen des Pico am Endpunkt `/loki/api/v1/raw` an und gibt sie an das bestehende `loki.write` weiter [28]. Der Zeitstempel kommt von Alloy.
- Das Label `job = "picow"` ist, wie bei den Containern, das Suchlabel in Loki.
- **Docker:** Der Port 9999 muss im Compose-Dienst veröffentlicht sein. Ohne Freigabe hört die Komponente nur im Container, der Pico bekommt `HTTP -1`. Das habe ich bei dieser Inbetriebnahme mit `docker port <Container>` gefunden: Die Liste zeigte nur 12345 und 1514, kein 9999. Danach erschien `204` und die Zeile in Grafana.
- Geprüft am 21.12.2026: Die Zeile `moisture=… raw=… buzzer=…` erscheint in Grafana mit `{job="picow"}`.

Abfragen in Grafana (Explore, Datenquelle Loki):
```
{job="picow"}
avg_over_time({job="picow"} | logfmt | unwrap moisture [1m])
{job="picow"} | logfmt | moisture < 25
```
- Die erste zeigt die rohen Zeilen [34].
- Die zweite macht daraus eine Kurve der Bodenfeuchte. `| logfmt` zerlegt die Zeile in Felder, `unwrap moisture` nimmt das Feld als Zahl, `avg_over_time` mittelt über eine Minute [34] [35].
- Die dritte zeigt nur Zeilen mit zu trockener Erde, entsprechend der Alarmschwelle 25 % [34].
- Die Abfragen mit `logfmt` und `unwrap` habe ich noch nicht in deinem Grafana ausprobiert.

