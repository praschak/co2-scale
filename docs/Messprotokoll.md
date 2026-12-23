# Commissioning and test log

Status: 23 December 2026. A preliminary two-point calibration, independent verification mass, production firmware, web interface, Wi-Fi connection, and Home Assistant sensors have been tested on real hardware. High-load and long-term validation remain open.

## Summary

| Check | Result |
|---|---|
| M4 screws and hole spacing | Confirmed by the user |
| V5 printing | Completed |
| Wiring inspection | Visually plausible; electrical raw output confirmed |
| Final assembly and clearance under sustained load | Open |
| Toolchain | Arduino CLI 1.6.1, Arduino-ESP32 3.3.12, HX711 Arduino Library 0.7.5 |
| Raw build and upload | Passed on XIAO ESP32-C6 with native USB serial |
| Load and unload response | Confirmed with 597 g and 1328 g |
| Preliminary raw calibration | +104.050251 counts/g |
| Production calibration after a new tare | +106.005028 counts/g |
| Independent 1328 g check | 1332.68 g; deviation +4.68 g (+0.35%) |
| Restart under load | Passed at 597 g without automatic tare |
| Bottle references | 5900/8000 g, marked as estimated |
| Mechanical test near operating weight | Preliminary; sustained-load clearance still open |
| 72-hour drift measurement | Open |
| Production build and unit tests | Passed |
| Wi-Fi and HTTP | Verified, including reconnect after reboot |
| Home Assistant | Four entities verified with live values in the state recorder |

## Raw measurements, 23 December 2026

- Initial unloaded window: 93 valid samples, median −448332, minimum −448449, maximum −448243, span 206 counts. No timeout or saturation. One fragmented serial sample was discarded.
- First 597 g reference: 99 quiet samples, median −386214, range −386302 to −386109, span 193 counts.
- First zero return after 597 g: 79 samples, median −448679, range −448816 to −448564, span 252 counts. Difference from initial zero: −347 counts, approximately −3.34 g with the preliminary factor.
- Repeated 597 g load: 79 samples, median −386299, range −386405 to −386222, span 183 counts. Calculated weight with the first calibration: 596.18 g.
- Independent 1328 g mass: 79 samples, median −309666, range −309753 to −309557, span 196 counts. Calculated weight: 1332.68 g.
- Second zero return: 79 samples, median −448808, range −448904 to −448708, span 196 counts. Difference from initial zero: −476 counts, approximately −4.58 g.

Calibration command:

```sh
python3 tools/calibrate.py local/zero.log local/ref.log 597 --check local/check.log
```

Result:

```json
{
  "zero_raw": -448332,
  "reference_raw": -386214,
  "reference_g": 597.0,
  "counts_per_g": 104.05025125628141,
  "peak_to_peak_g": 1.9798126147010526,
  "check_g": 1332.6829904375543
}
```

Only complete raw-value lines were used. Fragmented serial samples, stale buffered values, and load transitions were excluded. Logs remain in the ignored `local/` directory.

## Production firmware

- Explicit empty-platform tare saved `zero_raw=-448936` with configuration version 1.
- `cal 597` saved `counts_per_g=106.00502777` and produced a live value of 597.0 g.
- Restart under 597 g preserved the configuration and returned 596.5–597.2 g without automatic tare.
- A bottle with accessories was independently estimated by a kitchen scale at approximately 6491 g. The scale reported 25 live values with median 6404.1 g and span 1.9 g. Because the reference was approximate, the calibration was left unchanged. The bottle was not confirmed as new and full.
- After bottle removal, 19 stable values had median +8.7 g, range +8.4 to +9.1 g, and raw median −448027. No automatic tare was applied. This residual offset is relevant to the planned long-term drift assessment.
- Four Python tests and six host-side C++ test groups passed. Tests cover both signs, invalid calibration and references, sensor errors, instability, saturation, removed and replacement bottles, fill limits, and the median filter.

## Web and network verification

- The English UI provides live weight once per second, 0%/100% references, new-full-bottle confirmation, tare, calibration, and debug data.
- `GET /ha/percent` returns `percent`, `valid`, and `state`; `GET /co2` returns the complete measurement.
- Wi-Fi and HTTP were verified from another host. Invalid references and an unconfirmed full-bottle request were rejected with HTTP 409.
- Estimated references of 5900/8000 g were saved through the actual POST API. With no bottle, the device reported `state=no_bottle` and `percent=null` while gross weight remained available.
- A reboot preserved zero, calibration, and references. Wi-Fi and HTTP reconnected automatically in 38.2 seconds. A physical access-point outage was not simulated.
- Initial HTTP delays above eight seconds were traced to periodic USB JSON output blocking the main loop. Disabling that automatic output reduced complete HTML responses to 0.11–0.27 seconds and status responses to 0.04–0.34 seconds. On-demand USB `status` remains available.
- Home Assistant configuration passed `check_config`. Fill level, remaining gas, gross weight, and measurement status were registered and observed with real values in the state recorder. No CO2/REST errors appeared in the relevant log window.

## Open work

- Verify sustained mechanical clearance, screw seating, PETG deformation, and cable forces near the real operating load.
- Check calibration with an accurately known mass near that load.
- Confirm the next new, full cylinder and replace estimated bottle references with actual values where possible.
- Measure long-term drift, including at least 72 hours under representative load and repeated zero-return checks.
- Exercise a real access-point failure and extended network recovery.
