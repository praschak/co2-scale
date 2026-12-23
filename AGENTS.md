# Local coding agent work order

## Goal and current status

This project measures a 2 kg CO2 cylinder connected to a Quooker CUBE and exposes whole-percent fill level in Home Assistant. There is no display. Perform technical work locally and coordinate short, explicit physical steps with the user in their preferred language.

- The V5 PETG design is printed for a Bambu A1 mini. M4 fit and hole spacing are confirmed. Final assembly, screw seating, clearance, and long-term behavior still require validation.
- Hardware: Seeed XIAO ESP32-C6, one HX711, and one four-wire 20 kg load cell. Build, upload, load changes, and preliminary calibration are confirmed on the actual device.
- `firmware/CO2_RawTest` remains a diagnostic sketch. `firmware/CO2_Scale` contains production measurement, persistent configuration, an English web UI, Wi-Fi reconnect, and Home Assistant endpoints.
- Keep `hardware/V5` as the reference design. No reprint is needed for software tests.
- Current calibration and bottle references are preliminary. High-load, mechanical-clearance, and 72-hour drift tests remain open.

## 1. Initial local workflow

1. Inspect existing tools and project files first. Prefer Arduino-ESP32 and **HX711 Arduino Library** by Bogdan Necula. Use the working local toolchain and determine the OS and serial port. Do not install a second toolchain unnecessarily.
2. Record board, core, and library versions in `docs/Messprotokoll.md`. Target `XIAO_ESP32C6`, native USB serial, and 115200 baud. Verify the FQBN and build the raw sketch unchanged before modifying it.
3. Ask the user to inspect solder joints before power-up. Identify the port through USB device information and, if needed, unplug/replug comparison. Flash only the identified target. Never perform a blanket flash erase. An upload replaces the running application.
4. Close serial monitors before upload and verify the port afterward. If the monitor is empty, check the USB data cable, port, USB CDC On Boot, reset, and competing monitor processes. Keep compiler and device errors separate.
5. Observe raw values at rest and with a stable load, then unload. A negative sign is valid. For timeouts, first check power and DT/SCK. For a frozen or saturated value, check wiring and mechanical assembly. Disconnect USB before wiring changes. Raw counts are not grams.

Example from the repository root, replacing `PORT` with the verified port:

```sh
arduino-cli version
arduino-cli core list
arduino-cli board list
arduino-cli board details --fqbn esp32:esp32:XIAO_ESP32C6
arduino-cli lib list
arduino-cli compile --fqbn esp32:esp32:XIAO_ESP32C6 firmware/CO2_RawTest
arduino-cli upload --port PORT --fqbn esp32:esp32:XIAO_ESP32C6 firmware/CO2_RawTest
arduino-cli monitor --port PORT --config baudrate=115200
```

## 2. Measurement and calibration

Follow `docs/Kalibrierung.md`. Calibrate the assembled scale with a known mass first, then define bottle references separately. Never tare automatically at boot. Restarting under load is normal operation. Do not invent measurements. If hardware is temporarily unavailable, continue with builds, logic, and tests while keeping hardware status open.

## 3. Production implementation

- Keep measurement independent from networking. Use outlier-resistant filtering such as a median and smoothed output. Separate measurement and publication intervals.
- Store the zero point, signed conversion factor, and bottle references with a configuration version in Preferences/NVS. Write only when values change. Validate after reboot. Keep empty-platform tare and full-bottle confirmation separate.
- The web UI supports live gross weight, fill references, new-full-bottle confirmation, tare, and calibration. `GET /co2` returns complete JSON and `GET /ha/percent` returns the minimal Home Assistant fill-level response. Configuration changes require explicit POST requests.
- Primary values are fill level 0–100%, remaining gas in grams, and gross weight in grams. Include measurement state, age of the last valid sample, and an estimated-reference flag. States include `uncalibrated`, `no_bottle`, `unstable`, `sensor_error`, and `valid`. Percent is unavailable for stale data, errors, and a removed bottle.
- Keep Wi-Fi retries nonblocking and restart the HTTP server after reconnection. Local measurement must continue through network loss.
- Optional low-level warnings and consumption estimates require stable long-term data, hysteresis, and exclusion of bottle changes and outages.
- Never commit real passwords, tokens, private keys, local logs, or secret configuration. `wifi_config.local.h` is intentionally ignored. Use placeholders in public documentation.
- Preserve unrelated projects and infrastructure. Public exports must not contain private IP addresses, hostnames, domains, backup paths, or access credentials.

## 4. Acceptance

- Reproducible build, verified target port, real raw-value test with load removal, and measured deviations in the test log.
- Test both calibration signs, missing calibration, sensor timeout, saturation, invalid references, removed bottle, bottle replacement, and reboot under load. Network loss must not block local measurement.
- Run the Python and host-side C++ tests and the ESP32 builds before publishing changes.
- Document source, build/upload commands, calibration operation, web configuration, and Home Assistant setup. Distinguish completed tests from open mechanical and long-term checks.
