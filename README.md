# CO2 Scale for Quooker CUBE

A local CO2 cylinder scale built around a Seeed XIAO ESP32-C6, an HX711 amplifier, and a four-wire 20 kg load cell. It provides a live web interface and Home Assistant integration without a display or cloud dependency. The repository includes the complete V5 PETG hardware as STL, STEP, and CadQuery source files.

## Features

- CO2 fill level from 0–100%, remaining gas, and live gross weight in grams
- English web UI with one-second updates, reference editing, tare, calibration, and new-full-bottle confirmation
- Persistent zero point, signed calibration factor, and bottle references in ESP32 Preferences/NVS
- Median filtering, smoothing, stability checks, saturation handling, and explicit error states
- Local operation during Wi-Fi or Home Assistant outages
- Wi-Fi reconnect with backoff and automatic HTTP server recovery
- Read-only JSON endpoints for Home Assistant and diagnostics
- `GET /ha/percent` for a minimal fill-level response and `GET /co2` for the complete measurement
- Responsive, self-contained web page with no external JavaScript or CSS dependencies

## Quick start

### 1. Hardware

Review [hardware and wiring](docs/Hardware.md) and print the parts from [`hardware/V5`](hardware/V5/README.md). Check screw fit, mechanical clearance, and stability before applying load. Use inert test weights first and secure the cylinder independently against tipping.

### 2. Build the firmware

Install Arduino CLI, the `esp32:esp32` core, and the **HX711 Arduino Library** by Bogdan Necula. Tested versions are ESP32 core 3.3.12 and HX711 library 0.7.5.

```sh
arduino-cli core install esp32:esp32
arduino-cli lib install "HX711 Arduino Library"
arduino-cli compile --fqbn esp32:esp32:XIAO_ESP32C6 firmware/CO2_Scale
```

Create the local Wi-Fi configuration and replace the placeholders:

```sh
cp firmware/CO2_Scale/wifi_config.example.h \
  firmware/CO2_Scale/wifi_config.local.h
```

`wifi_config.local.h` is ignored by Git. Identify the correct board port before uploading:

```sh
arduino-cli board list
arduino-cli upload --port PORT \
  --fqbn esp32:esp32:XIAO_ESP32C6 firmware/CO2_Scale
```

Open the device IP in a browser. The serial monitor prints it after the Wi-Fi connection succeeds.

### 3. Configure the scale

1. Keep the complete platform empty and stable, then select **Tare Empty Platform**.
2. Place a known mass on the platform and calibrate with its actual weight in grams.
3. Verify with a second independent mass and check the unloaded zero return.
4. Enter the gross weights representing 0% and 100%, including accessories in their operating position.
5. Only after installing a confirmed new, full bottle, use **Confirm New Full Bottle**. This derives the empty reference from the current full weight minus the nominal 2000 g CO2 content.

See [firmware operation](docs/Firmware.md) and [calibration](docs/Kalibrierung.md) for the complete procedure and serial commands.

### 4. Home Assistant

Replace `SCALE_IP` in [`homeassistant/co2_scale.yaml`](homeassistant/co2_scale.yaml) with the scale's address and copy it into the Home Assistant configuration directory. Add:

```yaml
rest: !include co2_scale.yaml
```

Validate and reload Home Assistant. The example creates fill level, remaining gas, gross weight, and measurement-status sensors. Dashboard cards can reference `sensor.co2_fill_level`, `sensor.co2_remaining`, `sensor.co2_gross_weight`, and `sensor.co2_status`.

## Repository layout

| Path | Contents |
|---|---|
| `firmware/CO2_Scale` | Production firmware, web UI, Wi-Fi configuration template, and measurement logic |
| `firmware/CO2_RawTest` | Minimal HX711 diagnostic sketch |
| `hardware/V5` | STL and STEP parts, assembly, and CadQuery source |
| `hardware/photos` | Wiring and assembly reference photos |
| `homeassistant` | Home Assistant REST sensor configuration |
| `docs` | Hardware, calibration, operation, and test records |
| `tools` | Offline calibration analysis and Python tests |
| `tests` | Host-side C++ tests for measurement and fill-level logic |

## Verification status

The V5 parts have been printed and the M4 fit has been checked. The raw diagnostic sketch and production firmware have been built and tested on the actual ESP32-C6. Load changes, preliminary calibration, independent test masses, persistence across reboot, Wi-Fi reconnect, web updates, and Home Assistant entities have been exercised. Long-term drift, final high-load behavior, mechanical clearance under sustained load, and references for the next new cylinder still require validation. See the [test log](docs/Messprotokoll.md).

## Safety

The 20 kg marking belongs to the load cell alone. The printed assembly has no certified load rating. Verify mechanical clearance, screw seating, PETG creep, and long-term drift before relying on measurements. Keep the cylinder upright and independently restrained. This project is not a gas safety device or leak detector.
