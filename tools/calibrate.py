"""Offline two-point HX711 check, using logs from CO2_RawTest. No device writes."""
import argparse
import json
import math
import re
from pathlib import Path
from statistics import median


def samples(text):
    values = []
    for line in text.splitlines():
        if any(marker in line for marker in ('antwortet nicht', 'not responding',
                                             'Messbereichsgrenze', 'Measurement limit')):
            raise ValueError('Sensor error or saturation in log')
        if 'Rohwert:' not in line:
            continue
        m = re.search(r'Rohwert:\s*([+-]?\d+)\s*$', line)
        if not m or not -8388608 < int(m[1]) < 8388607:
            raise ValueError('Invalid HX711 raw value')
        values.append(int(m[1]))
    if len(values) < 30:
        raise ValueError('At least 30 valid samples per log are required')
    return values


def fit(empty, loaded, grams):
    if not math.isfinite(grams) or grams <= 0:
        raise ValueError('Reference mass must be positive and finite')
    zero, ref = median(empty), median(loaded)
    delta = ref - zero
    spread = max(max(v) - min(v) for v in (empty, loaded))
    if abs(delta) <= 10 * spread:
        raise ValueError('Signal too weak or unstable. Capture new quiet measurement windows.')
    factor = delta / grams
    if not math.isfinite(factor) or factor == 0:
        raise ValueError('Implausible calibration factor')
    return dict(zero_raw=zero, reference_raw=ref, reference_g=grams,
                counts_per_g=factor, peak_to_peak_g=spread / abs(factor))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('empty', type=Path)
    parser.add_argument('loaded', type=Path)
    parser.add_argument('grams', type=float)
    parser.add_argument('--check', type=Path, help='Independent third log')
    args = parser.parse_args()
    def read(path):
        return samples(path.read_text(encoding='utf-8'))
    try:
        result = fit(read(args.empty), read(args.loaded), args.grams)
        if args.check:
            result['check_g'] = (median(read(args.check)) - result['zero_raw']) / result['counts_per_g']
        print(json.dumps(result, indent=2, allow_nan=False))
    except (OSError, ValueError) as error:
        parser.error(str(error))


if __name__ == '__main__':
    main()
