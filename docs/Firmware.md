# Production firmware and operation

## Overview

`firmware/CO2_Scale` measures locally with HX711 channel A, gain 128, on GPIO22 and GPIO23. A nine-sample window provides a median and stability check, followed by smoothed output. Measurement and publication are independent, and the device never tares automatically at boot.

- States: `uncalibrated`, `unstable`, `sensor_error`, `no_bottle`, and `valid`
- Live gross weight, whole-percent fill level, and remaining CO2 in grams
- Age of the last stable measurement and estimated-reference flag
- Persistent zero point, signed calibration factor, and bottle references with a configuration version
- NVS writes only after an explicit configuration change and only when values differ
- English web UI with one-second updates
- Read-only `GET /co2` with complete JSON and `GET /ha/percent` with minimal fill-level JSON
- Local measurement during Wi-Fi and Home Assistant outages

For sensor errors, instability, missing configuration, or a removed bottle, `valid=false` and `percent=null`. A removed bottle therefore does not appear as an empty cylinder.

## Build and tests

Install the [pinned toolchain](../README.md#build-and-flash) first. Run the following checks from the repository root. These commands compile both sketches without uploading. For a networked build, set up the local header below first.

```sh
mkdir -p local
python3 -m unittest discover -s tools -v
c++ -std=c++14 -Wall -Wextra -Werror \
  -I firmware/CO2_Scale tests/test_scale_logic.cpp \
  -o local/test_scale_logic
local/test_scale_logic
arduino-cli compile --fqbn esp32:esp32:XIAO_ESP32C6 firmware/CO2_RawTest
arduino-cli compile --fqbn esp32:esp32:XIAO_ESP32C6 firmware/CO2_Scale
```

Tested with Arduino CLI 1.6.1, Arduino-ESP32 3.3.12, and HX711 Arduino Library 0.7.5. The C++ tests cover both calibration signs, invalid calibration and references, sensor errors, instability, saturation, removed and replacement bottles, fill-level clamping, and the median window.

## Wi-Fi and HTTP

Create a local configuration and enter the real credentials only in that file:

```sh
test -f firmware/CO2_Scale/wifi_config.local.h || \
  cp firmware/CO2_Scale/wifi_config.example.h \
  firmware/CO2_Scale/wifi_config.local.h
```

`wifi_config.local.h` is excluded through `.gitignore`. Do not copy its contents into documentation, logs, Home Assistant exports, or commits. Without this file, Wi-Fi remains disabled and local measurement still works.

Identify the target port and close serial monitors before uploading:

```sh
arduino-cli board list
arduino-cli compile --upload --port PORT \
  --fqbn esp32:esp32:XIAO_ESP32C6 firmware/CO2_Scale
arduino-cli monitor --port PORT --config baudrate=115200
```

After connecting, the serial monitor prints `HTTP http://SCALE_IP/`.

```sh
curl http://SCALE_IP/api/status
curl http://SCALE_IP/co2
curl http://SCALE_IP/ha/percent
```

The English UI at `http://SCALE_IP/` provides fill level, remaining gas, live weight, fill references, new-full-bottle confirmation, tare, calibration, and debug values. It updates once per second and requires no external assets.

Keep the device on a trusted LAN. Anyone with HTTP access can change the calibration and bottle references. Avoid publishing the full status response, which includes the device address.

## Mobile dashboard

![Mobile dashboard with a valid reading, an empty platform and a sensor fault](images/mobile.webp)

These mobile screenshots show the [embedded page](../firmware/CO2_Scale/WebPage.h) in Chromium at 390 CSS pixels wide, using simulated status responses. The [desktop screenshot](images/dashboard.webp) shows the actual installation.

| State | How to read it |
|---|---|
| `valid` | The reading is stable and configured. Check the estimated-reference flag separately. |
| `no_bottle` | The gross weight is below the 500 g presence threshold. The gas percentage is unavailable. |
| `sensor_error` | Check power and wiring. The scale cannot provide a usable fill level. |
| `unstable` | Wait for the load to settle and check that the deck moves freely. |
| `uncalibrated` | Check the zero, conversion factor and bottle references. |

If the header shows **Offline**, disregard any previous values until the page reconnects.

## Endpoints

| Method and path | Purpose |
|---|---|
| `GET /` | English web interface |
| `GET /api/status` | Complete live JSON |
| `GET /co2` | Complete JSON for Home Assistant and diagnostics |
| `GET /ha/percent` | Minimal `percent`, `valid`, and `state` JSON |
| `POST /api/tare` | Tare an empty, stable platform |
| `POST /api/calibrate` | Calibrate with form field `grams=REFERENCE_MASS` |
| `POST /api/references` | Set `empty_g`, `full_g`, and `estimated=0|1` |
| `POST /api/bottle/full` | Confirm a new full bottle with `confirm=yes` |

Wi-Fi power saving is disabled. Reconnect uses the ESP32 automatic reconnect plus application retries with 15–60 second backoff. A full Wi-Fi reinitialization follows a prolonged outage. The HTTP server restarts after reconnection, and measurement remains nonblocking. A reboot and successful automatic reconnect were verified on the actual device.

## Serial commands

Open the monitor at 115200 baud and use `help` for the built-in list.

| Command | Purpose |
|---|---|
| `status` | Print one JSON status object |
| `tare` | Save the zero point of the complete, empty platform |
| `cal GRAMS` | Save a signed factor using the currently installed reference mass |
| `full` | Confirm a new full bottle and derive the empty reference using nominal 2000 g content |
| `refs EMPTY FULL ESTIMATED` | Set bottle references explicitly; `ESTIMATED` is `0` or `1` |

Periodic USB JSON output is disabled because it previously blocked the main loop and slowed HTTP responses. The web UI continues to update through `/api/status` once per second, while USB output remains available on demand through `status`.

## Calibration workflow

1. Fully assemble the scale and leave it empty on a level surface. After stable readings, use **Tare Empty Platform** or send `tare`.
2. Place an independently weighed reference mass centrally. Enter its actual mass and calibrate, for example `cal 597`.
3. Verify with a second known mass and check the unloaded zero return. Do not automatically correct zero drift with another tare.
4. Put accessories and hose into their operating position. Secure the bottle independently against tipping.
5. Choose one method. If both gross weights are known, enter them under **Fill References**. Mark estimates as such. If only a new, full 2 kg cylinder is available, select **Confirm Full Bottle** or send `full`. This replaces both references and estimates empty as full minus 2000 g. It leaves tare and conversion factor unchanged.

The scale's calibration was verified under a 597 g load and across reboot. The example references in the test log are estimates specific to that installation. A fresh device needs its own settings. High-load validation and long-term drift checks remain open.

## JSON fields

| Field | Meaning |
|---|---|
| `state` | Current measurement and configuration state |
| `valid` | True only when the fill level is usable |
| `calibrated`, `references_valid` | Separate calibration and bottle-reference status |
| `raw` | Latest HX711 count, not grams |
| `zero_raw`, `counts_per_g` | Stored zero point and signed conversion factor |
| `sensor_ok`, `stable` | Sensor and stability status |
| `gross_g` | Gross weight relative to the platform zero point |
| `remaining_g`, `percent` | Available when `valid=true` |
| `age_ms` | Age of the last stable measurement |
| `estimated_references` | True for derived bottle references |
| `empty_g`, `full_g` | Stored bottle references |
| `wifi_connected`, `rssi_dbm`, `ip` | Wi-Fi status, signal strength, and address |
| `uptime_ms`, `publish_interval_ms` | Uptime and web-publication interval |

## Home Assistant

Replace `SCALE_IP` in `homeassistant/co2_scale.yaml` and copy the file into the Home Assistant configuration directory. Add this include to `configuration.yaml`:

```yaml
rest: !include co2_scale.yaml
```

The configuration uses `http://SCALE_IP/co2` with a five-second polling interval and creates:

- `sensor.co2_fill_level`
- `sensor.co2_remaining`
- `sensor.co2_gross_weight`
- `sensor.co2_status`

Run Home Assistant's configuration check and reload the REST configuration or restart Home Assistant. Add the entities to a dashboard through **Settings → Devices & services → Entities** and the dashboard card editor.

For only a fill-level sensor, `http://SCALE_IP/ha/percent` provides the minimal response:

```yaml
rest:
  - resource: http://SCALE_IP/ha/percent
    scan_interval: 5
    sensor:
      - name: CO2 Fill Level
        unique_id: co2_scale_fill_percent
        value_template: "{{ value_json.percent }}"
        unit_of_measurement: "%"
        state_class: measurement
        availability: "{{ value_json.valid }}"
```

Before production use, validate actual bottle references, mechanical clearance under working load, calibration near operating weight, and long-term drift. See the [test log](Messprotokoll.md).
