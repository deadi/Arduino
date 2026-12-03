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
