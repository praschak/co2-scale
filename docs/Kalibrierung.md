# Two-stage calibration

## A. Convert raw counts to grams

1. Assemble all parts including deck, spacer, and feet. Let the empty platform rest on a level surface until the signal stabilizes. Store each measurement phase in `local/`, outside committed source files. Keep only quiet windows with at least 30 valid samples and no load changes.
2. Record the empty platform as `zero.log`. Place an independently weighed mass centrally on the deck and record its actual mass, including any container. After stabilization, save it as `ref.log`.
3. Verify with a second known mass and check the unloaded zero return. Repeat the sequence. The value 2000 below is an example and must be replaced by the actual reference mass.

```sh
python3 -m unittest discover -s tools -v
python3 tools/calibrate.py local/zero.log local/ref.log 2000 --check local/check.log
```

The tool reads `Rohwert: …` lines from the diagnostic sketch. It rejects short logs, saturation, reported sensor errors, and a small median difference relative to signal spread. These checks do not detect every frozen sensor or prove real accuracy. The tool does not write to the board.

```text
counts_per_g = (median_loaded - median_empty) / reference_mass_g
gross_g = (raw - zero_raw) / counts_per_g
```

Negative factors are valid. The platform weight is included in the empty zero point. Do not replace a signed factor with its absolute value. Test a restart under stable load. Where possible, measure drift for 72 hours near the intended working load and repeat after unloading and repositioning. Drift comparable to expected daily consumption is significant.

## B. Convert gross weight to fill level

The following values are user observations or estimates, not measurements from this scale:

| Observation | Grams |
|---|---:|
| Loose empty cylinder | 4889 |
| Loose full cylinder | 7000 |
| After about two months with regulator and key | 6636 |
| Preliminary empty weight connected | 5900 |
| Preliminary full weight connected | 8000 |

Nominal CO2 content is 2000 g. The two loose weights differ by 2111 g, but it is unknown whether both cylinders had the same tare weight. That difference is not a precise gas-content measurement. The effective weight of accessories and hose was estimated. Keep the key, hose, and regulator in the same position for every measurement. Whenever possible, record the same cylinder both full and empty while connected.

Once the scale is calibrated and a bottle is stably installed, preliminary limits may be used. Accept only finite values with `full_g > empty_g`.

```text
remaining_g = clamp(gross_g - empty_g, 0, full_g - empty_g)
percent = round(100 * remaining_g / (full_g - empty_g))
```

Example checks using the preliminary connected references:

| Gross weight | Expected result |
|---:|---|
| 5900 g | 0% |
| 6636 g | 736 g and 35% |
| 6950 g | 50% |
| 8000 g | 100% |
| Empty platform | No bottle; percentage unavailable |

Save a new full-bottle gross value only after explicit confirmation. If the new cylinder's empty weight is unknown, derive it as full weight minus the nominal 2000 g and mark it as estimated. Do not blindly reuse another cylinder's tare weight. Re-reference if accessories change. Bottle replacement never changes the load-cell calibration factor.
