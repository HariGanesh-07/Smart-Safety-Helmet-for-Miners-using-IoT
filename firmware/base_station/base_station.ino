/*
 * Smart Safety Helmet - Base Station
 * Receives LoRa telemetry from helmet nodes and uploads to Firebase RTDB.
 *
 * Packet: H<id>,<seq>,<temp>,<hum>,<gas>,<hr>,<spo2>,<accel_g>,<flags>
 */
#include <SPI.h>
#include <LoRa.h>
#include <WiFi.h>
#include <Firebase_ESP_Client.h>
#include <addons/TokenHelper.h>
#include "secrets.h"

#define PIN_LORA_SS    5
#define PIN_LORA_RST   14
#define PIN_LORA_DIO0  26
#define LORA_FREQ_HZ   433E6

FirebaseData fbdo;
FirebaseAuth auth;
FirebaseConfig config;

void connectWifi() {
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  while (WiFi.status() != WL_CONNECTED) { delay(500); Serial.print("."); }
  Serial.println("\nWiFi connected");
}

void uploadPacket(const String &pkt, int rssi) {
  int id, flags;
  unsigned long seq;
  float temp, hum, hr, spo2, accel;
  int gas;

  int n = sscanf(pkt.c_str(), "H%d,%lu,%f,%f,%d,%f,%f,%f,%d",
                 &id, &seq, &temp, &hum, &gas, &hr, &spo2, &accel, &flags);
  if (n != 9) { Serial.println("Malformed packet dropped"); return; }

  FirebaseJson json;
  json.set("seq", (int)seq);
  json.set("temperature_c", temp);
  json.set("humidity_pct", hum);
  json.set("gas_adc", gas);
  json.set("heart_rate_bpm", hr);
  json.set("spo2_pct", spo2);
  json.set("accel_g", accel);
  json.set("flags", flags);
  json.set("rssi_dbm", rssi);
  json.set("rx_uptime_ms", (int)millis());

  String base = "/helmets/" + String(id);
  if (!Firebase.RTDB.setJSON(&fbdo, base + "/latest", &json))
    Serial.println(fbdo.errorReason());
  if (!Firebase.RTDB.pushJSON(&fbdo, base + "/history", &json))
    Serial.println(fbdo.errorReason());
}

void setup() {
  Serial.begin(115200);
  connectWifi();

  LoRa.setPins(PIN_LORA_SS, PIN_LORA_RST, PIN_LORA_DIO0);
  if (!LoRa.begin(LORA_FREQ_HZ)) { Serial.println("LoRa init failed"); while (true) delay(1000); }

  config.api_key = FIREBASE_API_KEY;
  config.database_url = FIREBASE_DATABASE_URL;
  auth.user.email = FIREBASE_USER_EMAIL;
  auth.user.password = FIREBASE_USER_PASSWORD;
  config.token_status_callback = tokenStatusCallback;
  Firebase.begin(&config, &auth);
  Firebase.reconnectWiFi(true);
}

void loop() {
  if (LoRa.parsePacket() > 0) {
    String pkt;
    while (LoRa.available()) pkt += (char)LoRa.read();
    int rssi = LoRa.packetRssi();
    Serial.println(pkt + "  RSSI=" + rssi);
    if (Firebase.ready()) uploadPacket(pkt, rssi);
  }
}
