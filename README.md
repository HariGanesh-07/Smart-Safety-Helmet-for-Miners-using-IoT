# Smart Safety Helmet for Miners using IoT

An IoT-based wearable safety monitoring system for underground mining. The helmet node continuously monitors environmental hazards, worker vitals and impact events, transmits telemetry over LoRa to a base station, raises emergency alerts over GSM (SMS), and exposes live data on a Firebase dashboard.

Author: Hariganesh S, B.Tech ECE (Embedded Systems and IoT), JAIN (Deemed-to-be University)
Project period: Aug 2023 - Sept 2025

---

## 1. Problem Statement

- Underground mines have poor or no cellular/Wi-Fi coverage, so conventional IoT links are unreliable.
- Major risks: toxic or combustible gas build-up, heat stress, falls and impacts, and delayed emergency response.
- Goal: low-cost, low-power wearable that detects abnormal conditions on the worker and reports them to a surface station with minimal latency.

## 2. Key Features

- Multi-sensor acquisition: gas/smoke, temperature and humidity, heart rate and SpO2, 3-axis acceleration.
- Threshold-based hazard and accident detection with local buzzer alert.
- Long-range, low-power telemetry using SX1278 LoRa (433 MHz class).
- Emergency SMS alert using SIM800L GSM module, independent of the LoRa link.
- Remote monitoring dashboard backed by Firebase Realtime Database.
- Configurable thresholds and pin mapping in a single header (`config.h`).

## 3. System Architecture

The system has two nodes:

1. Helmet node (worn by the miner)
   - Reads sensors, evaluates alert conditions, drives local buzzer.
   - Sends periodic telemetry over LoRa.
   - Sends SMS over GSM on emergency events.
2. Base station (surface)
   - Receives LoRa packets.
   - Pushes parsed telemetry to Firebase Realtime Database over Wi-Fi.

Data flow: Sensors -> MCU (helmet) -> LoRa -> MCU (base station) -> Firebase -> Dashboard. Emergency path: MCU (helmet) -> GSM -> SMS to supervisor.

See `docs/system_design.md` for packet format, alert logic and design decisions.

## 4. Hardware

- Microcontroller: ESP32 DevKit (both nodes)
- ADXL345: 3-axis accelerometer, fall/impact detection (I2C)
- DHT11: temperature and humidity
- MAX30100: heart rate and SpO2 (I2C)
- MQ-2: combustible gas and smoke (analog)
- SX1278 (Ra-02): LoRa transceiver (SPI)
- SIM800L: GSM/GPRS module for SMS (UART)
- Buzzer: local alert

Pin mapping, wiring notes and BOM: `docs/hardware.md`.

## 5. Repository Structure

- `firmware/helmet_node/` : sensor acquisition, alert logic, LoRa TX, GSM SMS (`helmet_node.ino`, `config.h`)
- `firmware/base_station/` : LoRa RX and Firebase upload (`base_station.ino`, `secrets.example.h`)
- `docs/hardware.md` : BOM, pin mapping, wiring notes
- `docs/system_design.md` : packet format, alert flow, design decisions, limitations
- `LICENSE`, `README.md`

## 6. Getting Started

Prerequisites:
- Arduino IDE 2.x with ESP32 board package
- Libraries (Library Manager): `LoRa` (Sandeep Mistry), `Adafruit ADXL345`, `Adafruit Unified Sensor`, `DHT sensor library`, `MAX30100lib` (OXullo Intersecans), `Firebase ESP Client` (Mobizt)

Steps:
1. Wire the helmet node as described in `docs/hardware.md`.
2. Open `firmware/helmet_node/helmet_node.ino`, edit `config.h` (thresholds, supervisor phone number), upload.
3. Copy `firmware/base_station/secrets.example.h` to `secrets.h` and fill in Wi-Fi and Firebase credentials. Never commit `secrets.h`.
4. Open `firmware/base_station/base_station.ino`, upload to the second ESP32.
5. Open the Serial Monitor at 115200 baud on both nodes to verify telemetry.

## 7. Alert Logic (default thresholds)

- Gas: MQ-2 ADC reading above `GAS_ALERT_ADC`
- Temperature: above `TEMP_ALERT_C`
- Heart rate: outside `HR_MIN_BPM` to `HR_MAX_BPM`
- SpO2: below `SPO2_MIN_PCT`
- Fall/impact: acceleration magnitude above `IMPACT_G`

All values are defined in `config.h` and must be calibrated for the sensors and environment in use.

## 8. Performance Characteristics

Values below are design figures derived from component datasheets and the firmware configuration (`config.h`).

- Telemetry interval: 2 s per helmet (`SAMPLE_INTERVAL_MS = 2000`)
- Worst-case hazard detection latency (event to local buzzer): about 2 s, bounded by the sampling interval
- LoRa packet: ASCII CSV of roughly 40 to 50 bytes; airtime about 0.1 s at the default SF7, 125 kHz bandwidth, CR 4/5
- LoRa range: up to about 2 km line-of-sight with a standard 433 MHz antenna (link-budget estimate); reduced in underground tunnels
- Emergency SMS: rate-limited to one message per 60 s (`SMS_COOLDOWN_MS`); delivery time depends on GSM network coverage
- Cloud update: Firebase record written on every received packet, subject to base station Wi-Fi
- Sensor ratings: ADXL345 configured for +/-16 g; DHT11 accuracy about +/-2 C and +/-5 % RH; MQ-2 requires a warm-up period and per-unit calibration; MAX30100 readings are sensitive to motion and contact quality

## 9. Limitations and Future Work

- DHT11 and MQ-2 are low-cost and need per-unit calibration; MQ-2 is not gas-selective.
- Threshold-based detection can be replaced with sensor fusion or a lightweight ML classifier.
- Add GPS for worker localisation and LoRa mesh/multi-hop for deeper tunnels.
- Add OTA updates, battery monitoring and power optimisation with deep sleep.
- Add a web/mobile dashboard with historical analytics and alert acknowledgement.

## 10. License

MIT License. See `LICENSE`.

## 11. Contact

Hariganesh S - ecehariganesh.ju@gmail.com - www.linkedin.com/in/hariganesh-s
