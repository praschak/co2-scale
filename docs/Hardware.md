# Existing hardware and wiring

The XIAO is powered through USB-C. Power the HX711 from the 3V3 output. Leave VBUS disconnected. Wire colors in the two tables describe separate cable bundles.

| XIAO ESP32-C6 | HX711 P1 | Observed color |
|---|---|---|
| GND | GND | Black |
| D4 / GPIO22 | DT / DOUT | Blue |
| D5 / GPIO23 | SCK / PD_SCK | Green or turquoise |
| 3V3 | VCC | White |

| Load cell | HX711 P2 |
|---|---|
| Red | E+ |
| Black | E− |
| White | A− |
| Green | A+ |
| Unused | B− and B+ |

Use channel A with gain 128. Identify pins from the board markings. Photos show the boards in different orientations. The connections were reconstructed visually and have not been verified by continuity measurements. Wire colors alone do not prove the load cell's internal assignment. If the sign is reversed, keep the calibration factor signed rather than swapping behavior in software.

## Photos

| Photo | Purpose |
|---|---|
| [XIAO after soldering](../hardware/photos/IMG_9230.jpg) | USB-C on the left, D4 and D5 below |
| [HX711 after soldering](../hardware/photos/IMG_9231.jpg) | P1 above, E+ at lower left |
| [Bare connectors and dimensions](../hardware/photos/IMG_9177.jpg) | P1 below with markings exposed |
| [Housing before wiring](../hardware/photos/IMG_9196.jpg) | Cable path and mounting position |

## Mechanical checks

See the [V5 assembly](../hardware/V5/Assembly.step) and [section view](../hardware/V5/Layout.png). The end with the cable outlet is fixed to the base. A 4 mm spacer sits between the metal bar and deck at the opposite end. Use two M4 × 16 screws with flat washers at each end. Only the load cell connects the two halves. The nominal annular gap is 2.15 mm and must remain open throughout the measurement range. Cables, USB lead, hose, and cylinder restraint must not transmit changing forces to the deck.

Use stable, tip-resistant test weights. The 20 kg value belongs to the load cell, not to a certified load rating for the printed assembly. Secure the cylinder upright and independently against tipping. This scale is not a gas safety device.

## Technical references

- [Seeed XIAO ESP32-C6 and pinout](https://wiki.seeedstudio.com/xiao_esp32c6_getting_started/)
- [Arduino-ESP32 board definitions](https://github.com/espressif/arduino-esp32/blob/master/boards.txt)
- [HX711 library](https://github.com/bogde/HX711)
- [HX711 datasheet](https://cdn.sparkfun.com/datasheets/Sensors/ForceFlex/hx711_english.pdf)
