/*
 * Smart Safety Helmet - Helmet Node
 * Sensors: ADXL345, DHT11, MAX30100, MQ-2
 * Links:   SX1278 LoRa (telemetry), SIM800L GSM (emergency SMS)
 *
 * Reference firmware. Verify pins/thresholds in config.h against hardware.
 */
#include <SPI.h>
#include <Wire.h>
#include <LoRa.h>
#include <DHT.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_ADXL345_U.h>
#include <MAX30100_PulseOximeter.h>
#include "config.h"

DHT dht(PIN_DHT, DHT11);
Adafruit_ADXL345_Unified accel(12345);
PulseOximeter pox;
HardwareSerial gsm(2);

struct Telemetry {
  float tempC, humidity, accelG, hr, spo2;
  int gasAdc;
  uint8_t flags;
};

uint32_t seqNo = 0;
uint32_t lastSample = 0;
uint32_t lastSms = 0;
bool smsSentOnce = false;

// ---------- GSM ----------
bool gsmCommand(const char *cmd, const char *expect, uint32_t timeoutMs) {
  gsm.println(cmd);
  uint32_t start = millis();
  String resp;
  while (millis() - start < timeoutMs) {
    while (gsm.available()) resp += (char)gsm.read();
    if (resp.indexOf(expect) >= 0) return true;
    pox.update();                       // keep MAX30100 serviced while waiting
  }
  return false;
}

void sendSms(const String &text) {
  if (smsSentOnce && millis() - lastSms < SMS_COOLDOWN_MS) return;  // rate limit
  if (!gsmCommand("AT+CMGF=1", "OK", 1000)) return;
  String cmd = String("AT+CMGS=\"") + SUPERVISOR_PHONE + "\"";
  if (!gsmCommand(cmd.c_str(), ">", 3000)) return;
  gsm.print(text);
  gsm.write(26);                        // Ctrl+Z terminates message
  lastSms = millis();
  smsSentOnce = true;
}

// ---------- Sensing ----------
uint8_t evaluateFlags(const Telemetry &t) {
  uint8_t f = 0;
  if (t.gasAdc >= GAS_ALERT_ADC)                       f |= FLAG_GAS;
  if (t.tempC >= TEMP_ALERT_C)                         f |= FLAG_TEMP;
  if (t.hr > 0 && (t.hr < HR_MIN_BPM || t.hr > HR_MAX_BPM)) f |= FLAG_HR;     // hr==0: no valid reading
  if (t.spo2 > 0 && t.spo2 < SPO2_MIN_PCT)             f |= FLAG_SPO2;
  if (t.accelG >= IMPACT_G)                            f |= FLAG_IMPACT;
  return f;
}

Telemetry readSensors() {
  Telemetry t{};
  t.tempC    = dht.readTemperature();
  t.humidity = dht.readHumidity();
  if (isnan(t.tempC))    t.tempC = -1;
  if (isnan(t.humidity)) t.humidity = -1;
  t.gasAdc   = analogRead(PIN_MQ2);

  sensors_event_t e;
  accel.getEvent(&e);
  t.accelG = sqrtf(e.acceleration.x * e.acceleration.x +
                   e.acceleration.y * e.acceleration.y +
                   e.acceleration.z * e.acceleration.z) / 9.80665f;

  t.hr   = pox.getHeartRate();
  t.spo2 = pox.getSpO2();
  t.flags = evaluateFlags(t);
  return t;
}

// ---------- LoRa ----------
void sendTelemetry(const Telemetry &t) {
  char buf[96];
  snprintf(buf, sizeof(buf), "H%d,%lu,%.1f,%.1f,%d,%.0f,%.0f,%.2f,%u",
           HELMET_ID, (unsigned long)seqNo++, t.tempC, t.humidity, t.gasAdc,
           t.hr, t.spo2, t.accelG, t.flags);
  LoRa.beginPacket();
  LoRa.print(buf);
  LoRa.endPacket();
  Serial.println(buf);
}

String describeFlags(uint8_t f) {
  String s;
  if (f & FLAG_GAS)    s += "GAS ";
  if (f & FLAG_TEMP)   s += "HIGH-TEMP ";
  if (f & FLAG_HR)     s += "ABNORMAL-HR ";
  if (f & FLAG_SPO2)   s += "LOW-SPO2 ";
  if (f & FLAG_IMPACT) s += "FALL/IMPACT ";
  return s;
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_BUZZER, OUTPUT);
  digitalWrite(PIN_BUZZER, LOW);

  Wire.begin();
  dht.begin();
  if (!accel.begin()) Serial.println("ADXL345 not found");
  accel.setRange(ADXL345_RANGE_16_G);
  if (!pox.begin()) Serial.println("MAX30100 not found");

  gsm.begin(GSM_BAUD, SERIAL_8N1, PIN_GSM_RX, PIN_GSM_TX);

  LoRa.setPins(PIN_LORA_SS, PIN_LORA_RST, PIN_LORA_DIO0);
  if (!LoRa.begin(LORA_FREQ_HZ)) Serial.println("LoRa init failed");
}

void loop() {
  pox.update();                         // must be called frequently
  if (millis() - lastSample < SAMPLE_INTERVAL_MS) return;
  lastSample = millis();

  Telemetry t = readSensors();
  digitalWrite(PIN_BUZZER, t.flags ? HIGH : LOW);
  sendTelemetry(t);

  if (t.flags) {
    sendSms(String("ALERT Helmet ") + HELMET_ID + ": " + describeFlags(t.flags));
  }
}
