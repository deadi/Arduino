# IO5: alles auf dem Pico W

Ein Raspberry Pi Pico W (RP2040 mit WLAN) misst die Bodenfeuchte (kapazitiver Sensor mit analogem Ausgang), zeigt sie auf dem OLED an, spielt eine Melodie bei zu trockener Erde und sendet die Werte an Grafana Alloy. Es gibt keinen Mega 2560 und keinen Pegelwandler. Das OLED ist im Smoke Test `SmokeTest_PicoW_OLED` erfolgreich geprüft (gleiche Pins, Adresse und Einstellung). Ebenfalls geprüft (am 21.12.2026): Taster, Bodenfeuchtesensor mit Kalibrierung und das Senden an Alloy bis in Grafana. Der Buzzer-Alarm ist noch nicht bestätigt, der Test mit `t` im Seriellen Monitor steht aus.

## Funktion

- Der Sensor wird jede Sekunde gelesen (GP26, 12-Bit-ADC, Mittelwert aus 16 Messungen). Der Rohwert wird mit zwei Kalibrierwerten in Prozent umgerechnet.
- Das OLED zeigt Bodenfeuchte, Rohwert, Buzzer-Zustand, WLAN und den HTTP-Status von Alloy.
- **Taster 1** schaltet das OLED ein und aus.
- **Taster 2** schaltet die Buzzer-Funktion ON/OFF.
- Die Melodie spielt einmal, wenn die Bodenfeuchte **unter 25 %** fällt (zu trocken, giessen). Erst über 30 % ist sie wieder bereit.
- Alle 10 s geht eine Zeile `moisture=63.0 raw=2100 buzzer=1` per HTTP POST an Alloy (Erfolg: HTTP 204).

## Schaltplan

![Schaltplan IO5](schaltplan.png)

| Pico W | Bauteil |
| ------ | ------- |
| GP26 (Pin 31) | Bodenfeuchtesensor, AOUT (analog, A0). VCC an 3V3(OUT) (Pin 36), GND an GND |
| GP4 / GP5 (Pin 6 / 7) | OLED SDA (blau) / SCL (gelb), wie im Smoke Test. VIN (rot) an 3V3(OUT) (Pin 36), GND (schwarz) an GND (Pin 38). Farben des STEMMA-QT-Kabels |
| GP9 (Pin 12) | über 1 kΩ an die Basis von Q1 (2N2222A) |
| GP14 (Pin 19) | Taster 1 gegen GND |
| GP15 (Pin 20) | Taster 2 gegen GND |
| VBUS (Pin 40) | 5 V vom USB, speist Buzzer (und später den HC-SR04) |
| GP6 / GP7 (Pin 9 / 10) | Ausbaustufe: HC-SR04 TRIG / ECHO, siehe unten |

![Pinout Raspberry Pi Pico](pinout.png)

Pinout des Raspberry Pi Pico, © Raspberry Pi Ltd. Der Pico W hat dieselben Pin-Nummern (Abbildung 2 im Pico-W-Datenblatt), nur die LED sitzt dort nicht an GP25, sondern am WLAN-Chip. Alle Pins dieser Tabelle (GP4/GP5 Pin 6/7, GP26 Pin 31, GP9 Pin 12, GP14/GP15 Pin 19/20, GP6/GP7 Pin 9/10, 3V3(OUT) Pin 36, GND Pin 38, VBUS Pin 40) habe ich gegen das Bild geprüft.

- **Buzzer:** Buzzer und 1 kΩ parallel zwischen VBUS und dem Kollektor von Q1, Emitter an GND. Der Pico schaltet nur den Transistor, der Buzzer-Strom fliesst nicht durch den Pin.
- **Taster:** Beide sind Schliesser (Taster, im Ruhezustand offen, beim Drücken geschlossen). `INPUT_PULLUP` im Pico, kein externer Widerstand: Der Pin hat einen eingebauten Pull-up (50 bis 80 kΩ). Eine Hardware-Entprellung ist nicht nötig, weil die Software ein Signal erst nach 50 ms stabil akzeptiert. Der Pin hat zudem einen Schmitt-Trigger. Die Begründung steht in `codeblocks.md`, Abschnitt 3.
- **OLED:** Adresse `0x3D` (A0-Jumper offen), bei gebrücktem Jumper `0x3C`. Pins, Adresse, I2C-Takt (1 MHz) und 500 ms Anlaufzeit sind identisch zum erfolgreichen `SmokeTest_PicoW_OLED`.
- Die GPIOs des Pico W laufen fest mit 3.3 V und vertragen höchstens ca. 3.8 V, also keine 5 V. Sensoren mit 5-V-Ausgang (zum Beispiel HC-SR04 ECHO) brauchen einen Teiler oder Pegelwandler.
- Vor dem Löten Pinfolge von Q1 prüfen (Datenblatt oder Multimeter), sie ist je nach Gehäuse verschieden.

## Bekannte Risiken

- **Pin-Regel:** `tools/check_humidity_pin.py` (CI) verlangt für jeden Feuchtesensor einen festen Pin pro Board. Beim Mega ist das D2 (DHT11), beim Pico W jetzt GP26 (`SOIL_HUMIDITY_PIN`). Ein analoger Sensor kann am Pico nicht an GP2 hängen, nur an GP26 bis GP28.
- **Sensor nur an 3V3:** Das Angebot nennt 3.3 bis 5.5 V Versorgung, aber keine Ausgangsspannung. Die ADC-Pins des Pico dürfen höchstens IOVDD + 0.3 V sehen. Mit 5 V Versorgung könnte AOUT darüber liegen, darum VCC an 3V3(OUT).
- **Kalibrierung:** Mit angestecktem GND gemessen: Luft 2750 (`SOIL_DRY_RAW`), Wasser bis zur Markierung 1297 bis 1300, eingetragen 1298 (`SOIL_WET_RAW`). Bei diesem Sensor sinkt der Rohwert mit der Nässe. Die ersten Werte (Luft 2746, Wasser 3892) waren ungültig, weil GND am Sensor abgesteckt war. Kapazitive Sensoren liefern nass einen kleineren Rohwert.
- **ADC-Rauschen:** Der Pico-W-Schaltregler und das WLAN stören die ADC-Messung. Darum der Mittelwert aus 16 Messungen. Schwankt der Wert stark, mehr Messungen oder einen Kondensator (100 nF) von AOUT gegen GND probieren.
- **Alarm zu trocken:** Die Melodie spielt, wenn die Bodenfeuchte unter 25 % fällt (Rohwert über etwa 2387). Wer das Giessen vergessen hat, wird erinnert. Ein Alarm "zu nass" ist nicht eingebaut.
- **WLAN:** `beginNoBlock` startet die Verbindung im Hintergrund. Das automatische Wiederverbinden nach einem Abbruch ist nicht geprüft.

## Ausbaustufe: Licht in Home Assistant

Nur angedacht, im Sketch stehen erst die Variablen (Block "Prototyp", `TRIG_PIN`, `ECHO_PIN`, `TRIGGER_DISTANCE_CM`, `LIGHT_ON_MS`, `light_on`, `light_on_since`). Die Logik fehlt noch.

**Ablauf:** Nähert sich jemand dem HC-SR04 auf weniger als `TRIGGER_DISTANCE_CM` (50 cm), schaltet der Pico ein Licht in Home Assistant ein. Nach `LIGHT_ON_MS` geht es wieder aus.

| Betrieb | `LIGHT_ON_MS` |
| ------- | ------------- |
| Test | 1 min (`60UL * 1000UL`) |
| Echt | 30 min (`30UL * 60UL * 1000UL`) |

**Verdrahtung (siehe Schaltplan, gestrichelt):**
- VCC an VBUS (5 V), GND an GND, TRIG an GP6.
- ECHO liefert 5 V, der Pico verträgt 3.3 V. Deshalb ein Teiler: ECHO über 1 kΩ an GP7, dazwischen 2 kΩ gegen GND (5 V × 2/3 = 3.3 V). Das Datenblatt nennt 5 V Betriebsspannung und TTL-Pegel.

**Schalten:** Home Assistant hat eine REST-Schnittstelle. Der Pico schickt einen HTTP POST an `http://<HA>:8123/api/services/light/turn_on` mit `Authorization: Bearer <Token>` und Body `{"entity_id": "light.xyz"}`, zum Ausschalten `light/turn_off`. Token und Entity gehören in `secrets.h`. Das Feld `entity_id` im Body ist aus meinem Wissen ergänzt und in diesen Quellen nicht geprüft.

**Offen:**
- Wer schaltet aus? Einfach: der Pico nach `LIGHT_ON_MS`. Robuster: eine Automation in Home Assistant, dann bleibt das Licht auch bei einem Pico-Absturz nicht an.
- Erneute Annäherung während das Licht an ist: Zeit neu starten oder ignorieren.
- Der Alloy-POST blockiert kurz (bis 2 s). Das Messen im 100-ms-Takt (wie beim Mega) geht damit nicht exakt.

## Einrichten

1. Boards Manager: `Raspberry Pi Pico/RP2040` (Earle F. Philhower), Board `Raspberry Pi Pico W`.
2. Für den Sensor ist keine Bibliothek nötig, `analogRead` gehört zum Core. Library Manager für das OLED: `Adafruit SSD1327` mit `Adafruit GFX` und `Adafruit BusIO` (BusIO verlangt `Adafruit GFX`, siehe dessen `library.properties`; die SSD1327-README nennt nur GFX).
3. `secrets.h.example` nach `secrets.h` kopieren und ausfüllen (steht in `.gitignore`):
   ```cpp
   #define WIFI_SSID "MEIN_WLAN"
   #define WIFI_PASS "MEIN_PASSWORT"
   #define ALLOY_URL "http://192.168.1.10:9999/loki/api/v1/raw"
   ```
4. Alloy nimmt die Zeilen mit `loki.source.api` an (Endpunkt `/loki/api/v1/raw`). In der `config.alloy`:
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
   Läuft Alloy in Docker, muss der Port im Compose-Dienst veröffentlicht sein (`ports: - "9999:9999"`) und der Container mit `docker compose up -d alloy` neu erzeugt werden. Ohne Port-Freigabe meldet der Pico `HTTP -1`. Mit `docker port <Container>` prüfen. Geprüft: Die Zeile erscheint in Grafana (Explore, Loki) mit `{job="picow"}`.
5. Hochladen, Serieller Monitor 115200. Zum Testen den Sensor aus der Erde in die Luft nehmen: der Rohwert steigt auf etwa 2750, die Bodenfeuchte fällt unter 25 % und die Melodie spielt. Ohne Feuchte geht der Test mit `t` im Seriellen Monitor.

## Dateien

| Datei | Inhalt |
| ----- | ------ |
| `IO5_PicoW-Feuchtigkeit-OLED-Buzzer-Alloy.ino` | Sketch |
| `melodie.h`, `pitches.h` | Melodie (Kopie aus IO3, ohne `delay()` abgespielt) |
| `secrets.h.example` | Vorlage für WLAN und Alloy |
| `schaltplan.png` | Schaltplan |
| `codeblocks.md` | Code in Blöcken mit Quellen und Folien |

## Quellen

Alle Quellen und Folien stehen hier in einer nummerierten Liste. Zitiert werden sie mit ihrer Nummer in [codeblocks.md](codeblocks.md), nicht in diesem Text. Die Nummern folgen dem ersten Auftreten dort. Internetquellen abgerufen am 15.12.2026, Nr. 6, 34 und 35 am 21.12.2026. Nr. 1 (Bild) und Nr. 5 (Angebot) hat der Nutzer am 21.12.2026 geliefert. Folien liegen im Obsidian-Vault, F. ist die Seite im PDF.

1. Raspberry Pi Ltd: Raspberry Pi Pico-series, Microcontroller documentation, Pinout-Diagramm des Raspberry Pi Pico (Bild `pinout.png` in diesem Ordner). https://www.raspberrypi.com/documentation/microcontrollers/pico-series.html Die Seite ist per Skript nicht abrufbar (HTTP 403, Cloudflare). Geprüft habe ich das Bild: Alle Pin-Nummern dieses Projekts stimmen, und der Pico W hat nach Abbildung 2 seines Datenblatts [2] dieselbe Nummerierung. Die Lizenz der Abbildung habe ich nicht geprüft.
2. Raspberry Pi Ltd: Raspberry Pi Pico W Datasheet, Abschnitt 3.2 General purpose I/O (GPIO fest 3.3 V). https://datasheets.raspberrypi.com/picow/pico-w-datasheet.pdf
3. Raspberry Pi Ltd: RP2040 Datasheet, Abschnitt 5.5.3.1 Absolute Maximum Ratings (Eingangsspannung höchstens IOVDD + 0.5 V, also ca. 3.8 V) und Tabelle der GPIO-Eigenschaften, Seite 592 (Pull-up 50 bis 80 kΩ, VIL höchstens 0.8 V, VIH mindestens 2.0 V bei 3.3 V, Schmitt-Trigger). https://datasheets.raspberrypi.com/rp2040/rp2040-datasheet.pdf
4. Adafruit: Adafruit Grayscale 1.5" 128x128 OLED Display, Pinouts (A0 offen = `0x3D`, gebrückt = `0x3C`). https://learn.adafruit.com/adafruit-grayscale-1-5-128x128-oled-display/pinouts
5. wishiot: Kapazitives Bodenfeuchtigkeitssensor-Modul 3,3V-5,5V, korrosionsbeständig, analoger Ausgang, Angebot auf AliExpress (Text vom 21.12.2026 aus dem Angebot kopiert, kein Link gespeichert). Es nennt Spannungsbereich 3.3 bis 5.5 V und analogen Ausgang, aber weder Ausgangsspannung noch Regler.
6. Philhower, Earle F.: Arduino-Pico Documentation, Analog I/O (12-Bit-ADC, Pins A0 bis A3, `analogRead`, `analogReadResolution`, Standard 10 Bit). https://arduino-pico.readthedocs.io/en/latest/analog.html
7. Elecfreaks: Ultrasonic Ranging Module HC-SR04, Datenblatt (5 V, Trigger 10 µs TTL, µs / 58 = cm). https://cdn.sparkfun.com/datasheets/Sensors/Proximity/HCSR04.pdf
8. Home Assistant: REST API (`POST /api/services/<domain>/<service>`, Bearer-Token). https://developers.home-assistant.io/docs/api/rest/ (leitet um auf https://contributors.home-assistant.io/core/internals/rest-api/). Das Feld `entity_id` im Body steht dort nicht.
9. Home Assistant: Light (Aktionen `light.turn_on` und `light.turn_off`). https://www.home-assistant.io/integrations/light/
10. Bachmann, Matthias: LE 2 – Quellen, Knoten und Maschensatz, Folie „Reihenschaltung von Widerständen“, F. 26. ZHAW, MAS Informatik, Modul 1.2 Hardwarenahe Programmierung. Datei: `HWNP_LE2_Einfuehrung_Elektro.pdf`.
11. Bachmann, Matthias: LE 2 – Digitale und analoge Eingänge, Folie „Schalter prellen, was tun?“ (Schalter Schliesser, Taster Öffner, Schalter 2-fach), F. 9. ZHAW, MAS Informatik, Modul 1.2 Hardwarenahe Programmierung. Datei: `HWNP_LE2_Digital_Analog_Eingaenge.pdf`.
12. Bachmann, Matthias: LE 2 – Digitale und analoge Eingänge, Folie „Abhilfe mit einer Hardware-Schaltung“ (Kondensator verzögert den Spannungsanstieg), F. 10. ZHAW, MAS Informatik, Modul 1.2 Hardwarenahe Programmierung. Datei: `HWNP_LE2_Digital_Analog_Eingaenge.pdf`.
13. Bachmann, Matthias: LE 2 – Digitale und analoge Eingänge, Folie „Digitaler Eingang - Integrierter Pull Up Widerstand“, F. 7. ZHAW, MAS Informatik, Modul 1.2 Hardwarenahe Programmierung. Datei: `HWNP_LE2_Digital_Analog_Eingaenge.pdf`.
14. Bachmann, Matthias: LE 2 – Digitale und analoge Eingänge, Folie „Software-Entprellung mit einem Sketch“, F. 15. ZHAW, MAS Informatik, Modul 1.2 Hardwarenahe Programmierung. Datei: `HWNP_LE2_Digital_Analog_Eingaenge.pdf`.
15. Bachmann, Matthias: LE 2 – Digitale und analoge Eingänge, Folie „Abhilfe mit einem Sketch“, F. 25. ZHAW, MAS Informatik, Modul 1.2 Hardwarenahe Programmierung. Datei: `HWNP_LE2_Digital_Analog_Eingaenge.pdf`.
16. Philhower, Earle F.: Arduino-Pico Documentation (WiFi, HTTP-Client, `tone`/`noTone`). https://arduino-pico.readthedocs.io/en/latest/index.html
17. Bachmann, Matthias: LE 4 – Einführung C Teil 2, Folie „Zeit“, F. 19. ZHAW, MAS Informatik, Modul 1.2 Hardwarenahe Programmierung. Datei: `HWNP_LE4_Einfuehrung C.pdf`.
18. Bachmann, Matthias: LE 6 – Einführung C++ parallele Verarbeitung mit Threads, Folie „Callback Methode“, F. 21. ZHAW, MAS Informatik, Modul 1.2 Hardwarenahe Programmierung. Datei: `HWNP_LE6_Einfuehrung C++.pdf`.
19. Bachmann, Matthias: LE 3 – Halbleiter, Folie „Funktionsweise Transistor als Schalter“, F. 26, 27. ZHAW, MAS Informatik, Modul 1.2 Hardwarenahe Programmierung. Datei: `HWNP_LE3_Einfuehrung_Elektro.pdf`.
20. Bachmann, Matthias: LE 3 – Halbleiter, Folie „Anwendungsbeispiel: Transistor als Schalter“, F. 28. ZHAW, MAS Informatik, Modul 1.2 Hardwarenahe Programmierung. Datei: `HWNP_LE3_Einfuehrung_Elektro.pdf`.
21. MAS ZFH in Informatik: Übungen Lerneinheit 3, Projekt Nr. 7 Piezzo Summer, Folie „Variante passiver Buzzer“, F. 2. Datei: `HWNP_LE3_Projekt.pdf`.
22. Philhower, Earle F.: Arduino-Pico Documentation, Wire (`setSDA`, `setSCL`). https://arduino-pico.readthedocs.io/en/latest/wire.html
23. Adafruit: Adafruit_SSD1327, Arduino-Bibliothek für SSD1327-OLEDs (Abhängigkeit Adafruit GFX). https://github.com/adafruit/Adafruit_SSD1327
24. Adafruit: Adafruit Grayscale 1.5" 128x128 OLED Display, Learn Guide (3.3-V-Regler und Pegelwandler auf dem Board, I2C oder SPI). https://learn.adafruit.com/adafruit-grayscale-1-5-128x128-oled-display
25. Bachmann, Matthias: LE 5 – IO Busse, Folie „I2C - Inter Integrated Chip (Bus)“, F. 7. ZHAW, MAS Informatik, Modul 1.2 Hardwarenahe Programmierung. Datei: `HWNP_LE5_IO-Busse.pdf`.
26. Bachmann, Matthias: LE 5 – IO Busse, Folie „I2C Signale“, F. 8, 9. ZHAW, MAS Informatik, Modul 1.2 Hardwarenahe Programmierung. Datei: `HWNP_LE5_IO-Busse.pdf`.
27. MAS ZFH in Informatik: Übungen Lerneinheit 5, Projekt Nr. 25 LCD Modul, Folie „Bibliothek Wire.h“, F. 17. Datei: `HWNP_LE5_Projekt.pdf`.
28. Grafana Labs: loki.source.api, Grafana Alloy Documentation (Endpunkt `/loki/api/v1/raw`, Zeilen im Body). https://grafana.com/docs/alloy/latest/reference/components/loki/loki.source.api/
29. Philhower, Earle F.: Arduino-Pico Documentation, WiFi (erwähnt nur indirekt, dass `begin()` blockieren kann; `beginNoBlock` steht in `WiFiClass.h` des installierten Cores). https://arduino-pico.readthedocs.io/en/latest/wifi.html
30. Bachmann, Matthias: LE 4 – Einführung C Teil 2, Folie „Sketch“, F. 16. ZHAW, MAS Informatik, Modul 1.2 Hardwarenahe Programmierung. Datei: `HWNP_LE4_Einfuehrung C.pdf`.
31. Bachmann, Matthias: LE 1 – Einführung Arduino, Folie „Arduino Programmstruktur“, F. 26. ZHAW, MAS Informatik, Modul 1.2 Hardwarenahe Programmierung. Datei: `HWNP_LE1_Einfuehrung_Arduino.pdf`.
32. Philhower, Earle F.: Arduino-Pico Documentation, Installation (Boards-Manager-URL, BOOTSEL). https://arduino-pico.readthedocs.io/en/latest/install.html
33. Bachmann, Matthias: LE 1 – Einführung Arduino, Folie „Neue Boards installieren (Board Manager)“, F. 24. ZHAW, MAS Informatik, Modul 1.2 Hardwarenahe Programmierung. Datei: `HWNP_LE1_Einfuehrung_Arduino.pdf`.
34. Grafana Labs: Log queries, Grafana Loki Documentation (Stream-Selektor, Parser `logfmt`, Label-Filter, `unwrap`). https://grafana.com/docs/loki/latest/query/log_queries/
35. Grafana Labs: Metric queries, Grafana Loki Documentation (Bereichsabfragen über `unwrap`, `avg_over_time`). https://grafana.com/docs/loki/latest/query/metric_queries/

Die Quelle 7 steht in `modularbeit_hw_prog` als Link auf radiolocman.com (nur eine Vorschauseite ohne Datenblatttext), hier ist das Datenblatt von Elecfreaks selbst verlinkt.
