# CO₂ Scale for 2 kg Cylinders

Weigh a connected 2 kg cylinder and see how much CO₂ is left, in grams and percent. The scale runs on USB-C, serves its own dashboard over Wi-Fi and feeds Home Assistant directly. It keeps weighing when the network drops.

[![V5 scale in graphite PETG, showing the raised cylinder rim, recessed screws and USB-C port](docs/images/scale.webp)](hardware/V5/README.md)

[Print & assemble](hardware/V5/README.md) · [Wire the boards](docs/Hardware.md) · [Flash the firmware](#build-and-flash) · [Calibrate](#calibration) · [Home Assistant](#home-assistant)

## Live dashboard

Open the scale’s address on your local network. The page refreshes once a second and includes the controls for calibration and bottle changes. All scripts and styles come from the ESP32.

![Desktop dashboard showing 26% fill, 554.2 g of CO₂ remaining and 6454.2 g gross weight, with the three configuration panels](docs/images/dashboard.webp)

**Why 26%?** The installed cylinder weighs 6454.2 g. Subtract the estimated empty assembly weight of 5900 g and 554.2 g remain. The configured span is 8000 − 5900 = 2100 g, so the display rounds 26.39% to **26%**. These are preliminary references from this build. The green `valid` badge means the reading passed the firmware checks. The estimates still need verification.

[See the mobile views and measurement states](docs/Firmware.md#mobile-dashboard) · [Browse the HTTP endpoints](docs/Firmware.md#endpoints)

## Inside the scale

The load cell is the only mechanical link between the base and the moving deck. Two screws fix the wired end to the base from below. At the opposite end, two screws pass through the deck and a loose 4 mm spacer into the bar. The spacer lets both large parts print flat.

[![Exploded V5 assembly showing the deck, upper spacer, load cell, base and feet](docs/images/exploded.webp)](hardware/V5/Assembly.step)

The renders use the V5 print meshes. Electronics, sensor, wiring and fasteners are simplified. The exploded view omits the two underside screws and wiring for clarity. See the [assembly photos](docs/Hardware.md#photos) and [dimensioned section](hardware/V5/Layout.png) for build details.

| Part | What to check |
|---|---|
| [Fit coupon](hardware/V5/00-Fit.stl) | Print first. Check both pairs of M4 threads at 10.3 mm pitch. |
| [Base](hardware/V5/01-Base-Stopper.stl) | 145 mm diameter, four flat adhesive feet and rear USB-C access |
| [Deck](hardware/V5/02-RimDeck.stl) | 120 mm clear opening with a 10 mm high rim. Check the cylinder foot including its boot. |
| [Upper spacer](hardware/V5/03-UpperSpacer.stl) | Print solid. Check that the nominal 2.15 mm gap around the deck stays open under load. |
| Fasteners | Four M4 × 16 socket head screws and four Ø8 × 0.8 mm flat washers |

Print in PETG with the [V5 settings and assembly instructions](hardware/V5/README.md). The [CadQuery source](hardware/V5/scale.py) and [individual STEP files](hardware/V5) are included for modifications.

![Open base with the aluminum load cell, green HX711 amplifier board and XIAO ESP32-C6 beside the USB-C opening](docs/images/inside.webp)

The four-wire load cell feeds channel A of the HX711. The XIAO ESP32-C6 supplies 3.3 V and reads DT on D4 (GPIO22) and SCK on D5 (GPIO23). Check the [pin tables and soldering photos](docs/Hardware.md) before connecting USB.

> **Prototype limits**  
> The 20 kg rating applies only to the load cell. The printed platform has no certified load rating. Test with inert weights first. Check clearance and screw seating, keep the hose slack and secure the cylinder upright independently of the rim. This scale cannot detect leaks or provide gas safety monitoring.

## Build and flash

From the repository root, use Arduino CLI to install the versions in the [test log](docs/Messprotokoll.md). Skip installation if you already have the toolchain.

```sh
INDEX=https://espressif.github.io/arduino-esp32/package_esp32_index.json
arduino-cli core update-index --additional-urls "$INDEX"
arduino-cli core install esp32:esp32@3.3.12 --additional-urls "$INDEX"
arduino-cli lib install "HX711 Arduino Library@0.7.5"
```

For the web UI, create the ignored local header **before compiling**. Replace both placeholders in `wifi_config.local.h`. Without this file the sketch builds for offline operation.

```sh
cd firmware/CO2_Scale
test -f wifi_config.local.h || cp wifi_config.example.h wifi_config.local.h
cd ../..
arduino-cli board list
```

Close other serial monitors. Replace `PORT` with the verified XIAO port, then build, upload and read the address printed after Wi-Fi connects.

```sh
arduino-cli compile --upload --port PORT \
  --fqbn esp32:esp32:XIAO_ESP32C6 firmware/CO2_Scale
arduino-cli monitor --port PORT --config baudrate=115200
```

Use a trusted LAN. The HTTP interface allows calibration changes without a login. Keep it off the public internet. For initial wiring checks, the [raw diagnostic sketch](firmware/CO2_RawTest) works over USB.

## Calibration

1. Assemble the platform and leave it empty and stable. Select **Tare Empty Platform**.
2. Center a known mass, enter its actual weight in grams and select **Calibrate with Reference Mass**. Verify with another mass and check the zero after unloading.
3. Install the cylinder with the regulator and hose in their normal positions. Choose **one** of the reference methods below.

| Available measurements | Action |
|---|---|
| Both installed gross weights | Enter the empty and full weights under **Fill References**. Mark estimates and save. |
| Only a new, full 2 kg cylinder | Select **Confirm Full Bottle** once stable. This replaces both references, using the measured gross weight as full and subtracting 2000 g to estimate empty. |

A bottle change leaves the zero and signed calibration factor intact. The ESP32 stores settings across restarts and never tares at boot. See [calibration math](docs/Kalibrierung.md) and [serial commands](docs/Firmware.md#serial-commands).

## Home Assistant

Copy [co2_scale.yaml](homeassistant/co2_scale.yaml) into the Home Assistant configuration directory and replace `SCALE_IP` with the scale’s address. In `configuration.yaml`, add the include below. If you already have a `rest:` list, append the file’s list item to it instead of creating a duplicate key.

```yaml
rest: !include co2_scale.yaml
```

Validate the configuration and reload REST or restart Home Assistant. The example polls `/co2` every five seconds for **fill level**, **remaining grams**, **gross weight** and **status**. For a [single fill sensor](docs/Firmware.md#home-assistant), `GET /ha/percent` returns a compact response.

```json
{"percent":26,"valid":true,"state":"valid"}
```

A removed cylinder produces `no_bottle` and a null percentage. An empty cylinder can still be present and read 0%.

## Verification

The [bench log](docs/Messprotokoll.md) records the V5 print, M4 fit, raw sensor response, preliminary calibration, reboot under load, Wi-Fi reconnect and four Home Assistant entities. An independent 1328 g mass read 1332.68 g during the initial check. That single result does not establish accuracy at cylinder weight.

Open checks include sustained-load clearance, PETG creep, 72-hour drift and measured references for the next cylinder. The [test instructions](docs/Firmware.md#build-and-tests) cover the [Python calibration tools](tools), [C++ logic tests](tests) and both [firmware sketches](firmware).
