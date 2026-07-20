# esp32-soil-moisture-mqtt — read a capacitive soil probe and publish moisture % to MQTT

Sample sketch for an [ESP32 dev board](https://fluidwire.com/) that reads a **capacitive soil-moisture probe** on an analog pin, converts the raw ADC reading into a calibrated **0–100% moisture** value, and publishes it to MQTT as a JSON message every 30 seconds.

Pattern shown: turning a raw analog sensor into a meaningful, calibrated percentage — the core of a smart-irrigation node.

## What you need

- 1x ESP32 dev board
- 1x capacitive soil-moisture sensor (analog output)
- MQTT broker
- WiFi network

## Wiring

| Sensor pin | ESP32 pin            |
|------------|----------------------|
| VCC        | 3V3                  |
| GND        | GND                  |
| AOUT       | GPIO34 (ADC1, input) |

Use an **ADC1** pin (GPIO32–39). ADC2 pins are unavailable while WiFi is active on the ESP32, so wiring the probe to an ADC2 pin gives garbage readings once connected.

## Required libraries

Install via Library Manager:

- **PubSubClient** by Nick O'Leary
- **ArduinoJson** by Benoit Blanchon

## Calibrate your probe (do this once)

Every capacitive probe reads slightly differently, so calibrate before trusting the percentage:

1. Flash the sketch, open Serial Monitor at **115200 baud**, and watch the `raw` value.
2. Hold the probe in air / bone-dry soil — note the raw reading. That's **DRY**.
3. Dip it in a glass of water up to the line — note the raw reading. That's **WET**.
4. Put those two numbers in `config.h` as `SOIL_RAW_DRY` and `SOIL_RAW_WET`.

For most capacitive probes DRY (~3200) is a **higher** count than WET (~1400). The mapping works either way round.

## Setup

1. Copy `config.h.example` → `config.h`. Fill in WiFi + MQTT + your calibration values.
2. Wire the probe.
3. Flash. Serial Monitor at **115200 baud**.

## Sample payload

```json
{"moisture_pct":42.5,"raw":2380,"uptime_s":120}
```

## Notes

- **Averaging**: each publish averages 16 ADC samples to smooth out noise from the probe's oscillator.
- **Clamping**: readings past your DRY/WET endpoints are clamped to 0% / 100%, so a slightly-off calibration never reports negative or >100% moisture.
- **Power the probe from a GPIO**: for battery nodes, drive the sensor VCC from a spare GPIO and switch it on only around each read to save power — pairs naturally with the deep-sleep sample.
- **Corrosion**: prefer *capacitive* probes over the cheap resistive forks — resistive probes corrode within weeks in soil.

## Security note

`config.h` holds your WiFi and MQTT credentials and is git-ignored — never commit it. Only `config.h.example` (with placeholder values) belongs in the repo. For anything beyond a demo broker, put the broker behind TLS and a username/password.

## License

MIT — see [LICENSE](LICENSE).

## Got stuck?

Drop by [fluidwire.com](https://fluidwire.com/) — happy to help.
