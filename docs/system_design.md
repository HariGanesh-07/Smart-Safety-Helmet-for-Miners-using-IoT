# System Design

## Design Decisions

- LoRa for worker-to-surface telemetry: long range and low power where cellular/Wi-Fi is unavailable.
- GSM SMS for emergencies: independent second channel, reaches a supervisor directly without needing the base station.
- Edge-side alert evaluation: the helmet raises the buzzer and SMS locally, so safety response does not depend on the cloud.
- Firebase Realtime Database: simple real-time sync and dashboarding without running a custom backend.

## Telemetry Packet (ASCII CSV over LoRa)

    H<id>,<seq>,<temp_C>,<hum_pct>,<gas_adc>,<hr_bpm>,<spo2_pct>,<accel_g>,<flags>

- id: helmet identifier
- seq: packet sequence number (detect packet loss)
- accel_g: acceleration magnitude in g
- flags: bitmask of active alerts
  - bit0 gas, bit1 temperature, bit2 heart rate, bit3 SpO2, bit4 fall/impact

Example: `H1,42,31.0,62.0,1850,78,97,1.02,0`

## Alert Flow

1. Sample sensors every SAMPLE_INTERVAL_MS.
2. Compare each reading to its threshold in config.h; build the flags bitmask.
3. If any flag is set: buzzer on, and send SMS (rate-limited by SMS_COOLDOWN_MS).
4. Transmit telemetry packet over LoRa on every cycle.
5. Base station parses the packet, adds RSSI and receive timestamp, and writes to Firebase.

## Firebase Data Model

- /helmets/<id>/latest: most recent telemetry (overwritten)
- /helmets/<id>/history: pushed telemetry records

## Known Limitations

- Heart rate/SpO2 from a helmet-mounted MAX30100 is sensitive to motion and contact quality; treat readings as indicative.
- Fixed thresholds do not adapt to individual baselines or ambient conditions.
- No packet acknowledgement or encryption on the LoRa link in the current version.
