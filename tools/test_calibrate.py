import unittest
from calibrate import fit, samples


def log(value):
    return ''.join(f'11:30:00 -> Rohwert: {value+i}\r\n' for i in [-1,0,1]*10)


class Check(unittest.TestCase):
    def test_both_signs(self):
        for direction in [1,-1]:
            f = fit(samples(log(700)), samples(log(700+direction*200000)), 2000)
            self.assertEqual(f['zero_raw'],700)
            self.assertEqual(f['counts_per_g'],direction*100)
            self.assertAlmostEqual(f['peak_to_peak_g'],0.02)

    def test_bad_logs(self):
        for text in ['', 'Rohwert: 12\n'*29, log(0)+'HX711 not responding.',
                     log(0)+'Rohwert: xxx',log(8388607),log(-8388608)]:
            with self.assertRaises(ValueError):
                samples(text)

    def test_bad_reference(self):
        for g in [0,-7,float('nan'),float('inf')]:
            with self.assertRaises(ValueError):
                fit(samples(log(0)),samples(log(60000)),g)

    def test_bad_signal(self):
        for diff in [0,1,19]:
            with self.assertRaises(ValueError):
                fit(samples(log(0)),samples(log(diff)),1000)


if __name__ == '__main__':
    unittest.main()
