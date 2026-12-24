import math
import unittest

from coupled_impulse_lab import (
    SPHERE_MASS_KG, CAPSULE_MASS_KG, TOTAL_MASS_KG,
    co_velocity, distributed_delta, ideal_trial,
)


class CoupledImpulseTests(unittest.TestCase):
    def test_equal_input(self):
        for v in (-5.0, 0.0, 40.0):
            self.assertAlmostEqual(co_velocity(v, v), v)

    def test_momentum_conserved(self):
        self.assertAlmostEqual(
            co_velocity(12.75, 90.0) * TOTAL_MASS_KG,
            12.75 * SPHERE_MASS_KG + 90.0 * CAPSULE_MASS_KG,
        )

    def test_single_body_delta(self):
        self.assertAlmostEqual(distributed_delta(sphere_delta=26.0), 26.0 * 300 / 376)
        self.assertAlmostEqual(distributed_delta(capsule_delta=90.0), 90.0 * 76 / 376)

    def test_order(self):
        for pad in (30.0, 90.0):
            base = ideal_trial(pad, "pad_only")
            before = ideal_trial(pad, "jump_before_pad_reset")
            between = ideal_trial(pad, "jump_between_reset_and_impulse")
            after = ideal_trial(pad, "jump_after_pad_impulse")
            jump = ideal_trial(pad, "jump_only")
            self.assertEqual(before.vertical_speed_m_s, base.vertical_speed_m_s)
            self.assertEqual(after.vertical_speed_m_s, jump.vertical_speed_m_s)
            self.assertAlmostEqual(between.vertical_speed_m_s, base.vertical_speed_m_s + jump.vertical_speed_m_s)
            self.assertGreater(between.ideal_apex_m, max(base.ideal_apex_m, jump.ideal_apex_m))

    def test_force_not_equated_with_override(self):
        self.assertAlmostEqual(
            ideal_trial(90, "pad_only").vertical_speed_m_s,
            ideal_trial(30, "pad_only").vertical_speed_m_s * 3,
        )

    def test_invalid(self):
        for bad in (0.0, -1.0, math.nan, math.inf):
            with self.assertRaises(ValueError):
                ideal_trial(bad, "pad_only")
        with self.assertRaises(ValueError):
            ideal_trial(30.0, "fake")
        with self.assertRaises(ValueError):
            co_velocity(math.nan, 0.0)


if __name__ == "__main__":
    unittest.main()
