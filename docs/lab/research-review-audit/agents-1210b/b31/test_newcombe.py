"""Golden checks for newcombe.py (rulings 2026-12-10 section 36; b11-newcombe-method10-check.md).

Run: python -I test_newcombe.py
"""
import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from newcombe import paired_interval, phi  # noqa: E402

# Six-digit goldens recorded in rulings section 36: (cells, level, method) -> (lower, upper)
EXACT = {
    ((20, 12, 2, 16), 0.95, 10): (0.056156, 0.329207),
    ((20, 12, 2, 16), 0.95, 8): (0.061805, 0.324162),
    ((34, 20, 1, 5), 0.90, 10): (0.203371, 0.422641),
    ((34, 20, 1, 5), 0.90, 8): (0.207473, 0.419933),
}

# Newcombe 1998 Table III printed four-digit limits (pp. 2641-2642, as transcribed in b11), 95%:
# cells -> (method 8 lower, upper, method 10 lower, upper)
TABLE_III = {
    (35, 14, 0, 1): (0.1573, 0.4149, 0.1461, 0.4175),
    (1, 98, 0, 1): (0.9174, 0.9916, 0.9171, 0.9916),
    (27, 0, 0, 27): (0.0, 0.0, -0.0351, 0.0351),
    (54, 0, 0, 0): (-0.0664, 0.0664, -0.0664, 0.0664),
    (0, 30, 0, 0): (0.8395, 1.0, 0.8395, 1.0),
    (2, 97, 1, 0): (0.8721, 0.9854, 0.8721, 0.9854),
    (20, 12, 2, 16): (0.0618, 0.3242, 0.0562, 0.3292),
}

# Six-digit values computed by this module for the remaining goldens (cross-checked against TABLE_III above).
COMPUTED = {
    ((35, 14, 0, 1), 10): (0.146074, 0.417462), ((35, 14, 0, 1), 8): (0.157320, 0.414872),
    ((1, 98, 0, 1), 10): (0.917087, 0.991643), ((1, 98, 0, 1), 8): (0.917406, 0.991584),
    ((27, 0, 0, 27), 10): (-0.035070, 0.035070), ((27, 0, 0, 27), 8): (0.0, 0.0),
    ((54, 0, 0, 0), 10): (-0.066414, 0.066414), ((0, 30, 0, 0), 10): (0.839468, 1.0),
    ((2, 97, 1, 0), 10): (0.872116, 0.985366),
}


class Goldens(unittest.TestCase):
    def test_exact_six_digits(self):
        for (cells, level, method), (lo, hi) in EXACT.items():
            r = paired_interval(*cells, level=level, method=method)
            self.assertAlmostEqual(r["lower"], lo, delta=5e-7, msg=(cells, level, method))
            self.assertAlmostEqual(r["upper"], hi, delta=5e-7, msg=(cells, level, method))

    def test_table_iii_four_digits(self):
        for cells, (l8, u8, l10, u10) in TABLE_III.items():
            r8 = paired_interval(*cells, level=0.95, method=8)
            r10 = paired_interval(*cells, level=0.95, method=10)
            for got, want in ((r8["lower"], l8), (r8["upper"], u8), (r10["lower"], l10), (r10["upper"], u10)):
                self.assertAlmostEqual(got, want, delta=5e-5, msg=cells)

    def test_computed_six_digits(self):
        for (cells, method), (lo, hi) in COMPUTED.items():
            r = paired_interval(*cells, level=0.95, method=method)
            self.assertAlmostEqual(r["lower"], lo, delta=5e-7, msg=(cells, method))
            self.assertAlmostEqual(r["upper"], hi, delta=5e-7, msg=(cells, method))

    def test_margin_zero_gives_phi_zero(self):
        for cells in ((54, 0, 0, 0), (0, 30, 0, 0), (36, 14, 0, 0)):
            self.assertEqual(phi(*cells, corrected=True), 0.0)
            self.assertEqual(phi(*cells, corrected=False), 0.0)

    def test_negative_phi_used_as_computed(self):
        self.assertAlmostEqual(phi(2, 97, 1, 0, corrected=True), -0.571489, delta=5e-7)
        self.assertEqual(phi(2, 97, 1, 0, corrected=True), phi(2, 97, 1, 0, corrected=False))

    def test_correction_floors_at_zero(self):
        self.assertEqual(phi(1, 98, 0, 1, corrected=True), 0.0)  # eh - fg = 1 < n/2 = 50
        self.assertGreater(phi(1, 98, 0, 1, corrected=False), 0.0)

    def test_t1_phi(self):
        self.assertAlmostEqual(phi(34, 20, 1, 5, corrected=True), 0.225374, delta=5e-7)
        self.assertAlmostEqual(phi(34, 20, 1, 5, corrected=False), 0.281718, delta=5e-7)

    def test_empty_table_not_estimable(self):
        self.assertIsNone(paired_interval(0, 0, 0, 0))


if __name__ == "__main__":
    unittest.main(verbosity=2)
