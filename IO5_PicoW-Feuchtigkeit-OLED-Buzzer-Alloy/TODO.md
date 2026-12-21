# TODO: IO5

## Grafana-Abfragen testen

Grafana, Explore, Datenquelle Loki, Zeitraum "Last 15 minutes". Die Abfragen sind noch nicht in diesem Grafana ausprobiert.

- [ ] **Rohe Zeilen.** Es muss alle 10 s eine Zeile `moisture=… raw=… buzzer=…` erscheinen.
  ```
  {job="picow"}
  ```
- [ ] **Bodenfeuchte als Kurve.** Auf "Time series" umschalten. Beim Giessen muss ein Sprung nach oben zu sehen sein. Zeigt die Abfrage nichts, zerlegt `| logfmt` die Zeile nicht.
  ```
  avg_over_time({job="picow"} | logfmt | unwrap moisture [1m])
  ```
- [ ] **Rohwert (zum Kalibrieren).** Luft etwa 2750, Wasser etwa 1298.
  ```
  avg_over_time({job="picow"} | logfmt | unwrap raw [1m])
  ```
- [ ] **Nur zu trockene Zeilen.** Alarmschwelle 25 %. In feuchter Erde darf nichts erscheinen.
  ```
  {job="picow"} | logfmt | moisture < 25
  ```
- [ ] **Buzzer-Zustand** (1 = ON, 0 = OFF). Taster 2 drücken, der Wert muss wechseln.
  ```
  avg_over_time({job="picow"} | logfmt | unwrap buzzer [1m])
  ```
- [ ] **Anzahl Meldungen** der letzten 5 Minuten. Bei 10 s Takt etwa 30. Wenn deutlich weniger ankommen, hängt der Pico oder das WLAN.
  ```
  count_over_time({job="picow"}[5m])
  ```

## Offen

- [ ] Buzzer-Alarm bestätigen: Melodie bei Rohwert über etwa 2387 (unter 25 %). Ohne Feuchte mit `t` im Seriellen Monitor testen.
- [ ] Dashboard in Grafana: Bodenfeuchte als Kurve mit Linie bei 25 %.
- [ ] Optional: Grafana-Alarm "zu trocken", wenn `moisture < 25` länger als 1 Stunde.
- [ ] Ausbaustufe HC-SR04 und Licht in Home Assistant, siehe README.
- [ ] Kondensator 100 nF am Taster nur einbauen, falls die Taster stören.
