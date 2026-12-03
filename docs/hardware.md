# Hardware

## Bill of Materials

- ESP32 DevKit x2 (helmet node, base station)
- ADXL345 accelerometer module
- DHT11 temperature/humidity sensor
- MAX30100 pulse oximeter module
- MQ-2 gas sensor module
- SX1278 (Ra-02) LoRa module x2
- SIM800L GSM module + SIM card
- Active buzzer
- LiPo battery + regulation (SIM800L needs ~4.0 V supply with 2 A peak current capability)

## Helmet Node Pin Mapping (ESP32)

- LoRa SX1278: SCK 18, MISO 19, MOSI 23, NSS 5, RST 14, DIO0 26 (3.3 V logic)
- I2C bus (ADXL345 at 0x53, MAX30100 at 0x57): SDA 21, SCL 22
- DHT11 data: GPIO 4
- MQ-2 analog out: GPIO 34 (ADC1, input-only)
- SIM800L: ESP32 TX2 (GPIO 17) -> SIM800L RXD, ESP32 RX2 (GPIO 16) <- SIM800L TXD
- Buzzer: GPIO 25

## Base Station Pin Mapping (ESP32)

- LoRa SX1278: same SPI mapping as helmet node

## Wiring Notes

- All modules operate at 3.3 V logic; do not feed 5 V logic into SX1278 or SIM800L.
- Power SIM800L from a dedicated supply with a bulk capacitor (470 uF or more); powering it from the ESP32 3.3 V pin causes brownouts and resets.
- MQ-2 needs a warm-up period (minutes) before readings are meaningful.
- Attach an antenna before powering any LoRa or GSM module.
- Share a common ground across all modules.
