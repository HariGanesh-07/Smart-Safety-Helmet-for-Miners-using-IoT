#pragma once

// ---------- Identity ----------
#define HELMET_ID            1
#define LORA_FREQ_HZ         433E6      // match module variant / local regulation

// ---------- Pins (ESP32) ----------
#define PIN_LORA_SS          5
#define PIN_LORA_RST         14
#define PIN_LORA_DIO0        26
#define PIN_DHT              4
#define PIN_MQ2              34
#define PIN_BUZZER           25
#define PIN_GSM_RX           16         // ESP32 RX2 <- SIM800L TXD
#define PIN_GSM_TX           17         // ESP32 TX2 -> SIM800L RXD

// ---------- Timing ----------
#define SAMPLE_INTERVAL_MS   2000UL
#define SMS_COOLDOWN_MS      60000UL

// ---------- Alert thresholds (calibrate per sensor/environment) ----------
#define GAS_ALERT_ADC        2500       // MQ-2 12-bit ADC counts
#define TEMP_ALERT_C         45.0f
#define HR_MIN_BPM           50.0f
#define HR_MAX_BPM           130.0f
#define SPO2_MIN_PCT         90.0f
#define IMPACT_G             2.5f       // acceleration magnitude in g

// ---------- GSM ----------
#define SUPERVISOR_PHONE     "+919999999999"   // example number in international format
#define GSM_BAUD             9600

// ---------- Alert flag bits ----------
#define FLAG_GAS             (1 << 0)
#define FLAG_TEMP            (1 << 1)
#define FLAG_HR              (1 << 2)
#define FLAG_SPO2            (1 << 3)
#define FLAG_IMPACT          (1 << 4)
