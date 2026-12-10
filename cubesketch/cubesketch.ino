#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
const char* SSID = "Carol's iPhone 20 Max Pro Mini S";
const char* PASS = "icysibelius";
const char* URL  = "http://172.20.10.12:8000/dashboard";
long timeOffset = 0;

void showBus(JsonObject data) {
  long now = millis() / 1000 + timeOffset;
  for (JsonObject a : data["arrivals"].as<JsonArray>()) {
    long mins = (a["eta_epoch_s"].as<long>() - now) / 60;
    Serial.printf("542 %s: %ld min%s\n", a["headsign"].as<const char*>(), mins, a["live"] ? " LIVE" : "");
  }
}

void setup() {
  Serial.begin(115200);
  int n = WiFi.scanNetworks();
  for (int i = 0; i < n; i++) Serial.println(WiFi.SSID(i));
  WiFi.begin(SSID, PASS);
  while (WiFi.status() != WL_CONNECTED) { delay(500); Serial.print("."); }
  Serial.printf("\nwifi ok %s\n", WiFi.localIP().toString().c_str());
}

void loop() {
  HTTPClient http;
  http.begin(URL);
  int code = http.GET();
  Serial.printf("http %d\n", code);
  if (code == 200) {
    JsonDocument doc;
    if (!deserializeJson(doc, http.getString())) {
      timeOffset = doc["generated_at"].as<long>() - millis() / 1000;
      for (JsonObject w : doc["widgets"].as<JsonArray>())
        if (w["type"] == "bus542") showBus(w["data"]);
    } else Serial.println("bad json");
  }
  http.end();
  delay(30000);
}

// #include <ArduinoJson.h>

// long timeOffset = 0;  // payload time minus board uptime, so the board knows "now"

// void showBus(JsonObject data) {
//   long now = millis() / 1000 + timeOffset;
//   for (JsonObject a : data["arrivals"].as<JsonArray>()) {
//     long mins = (a["eta_epoch_s"].as<long>() - now) / 60;
//     Serial.printf("542 %s: %ld min%s\n", a["headsign"].as<const char*>(),
//                   mins, a["live"] ? " LIVE" : "");
//   }
// }

// void setup() {
//   Serial.begin(115200);
//   Serial.println("ready");
// }

// void loop() {
//   if (!Serial.available()) return;
//   String line = Serial.readStringUntil('\n');
//   Serial.printf("rx %d bytes\n", line.length());
//   JsonDocument doc;
//   if (deserializeJson(doc, line)) { Serial.println("bad json"); return; }
//   Serial.printf("got %d widgets\n", doc["widgets"].size());
//   timeOffset = doc["generated_at"].as<long>() - millis() / 1000;
//   for (JsonObject w : doc["widgets"].as<JsonArray>())
//     if (w["type"] == "bus542") showBus(w["data"]);
// }




// void setup() { Serial.begin(115200); }

// void loop() {
//   Serial.println("alive");
//   while (Serial.available()) Serial.printf("got byte %d\n", Serial.read());
//   delay(1000);
// }