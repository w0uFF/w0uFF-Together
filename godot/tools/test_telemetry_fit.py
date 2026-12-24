import math
import unittest

from telemetry_fit import Sample, airborne_windows, fit_samples, samples_from_rows


def synthetic_samples():
    result = []
    for i in range(1200):
        t = i / 144
        # Exact continuous solution dv/dt = -1720 - 0.1*v in cm/s.
        v = (9000 + 17200) * math.exp(-0.1 * t) - 17200
        # Small deterministic measurement error, not stochastic test.
        v += 0.1 * math.sin(i)
        result.append(Sample(round(t * 1e6), v, v, 1, 2, True))
    return result


class TelemetryFitTests(unittest.TestCase):
    def test_synthetic_recovers_gravity_damping(self):
        fit = fit_samples(synthetic_samples())
        self.assertAlmostEqual(fit.gravity_m_s2, 17.2, delta=0.02)
        self.assertAlmostEqual(fit.damping_s_inv, 0.1, delta=0.002)
        self.assertAlmostEqual(fit.even_gravity_m_s2, fit.odd_gravity_m_s2, delta=0.02)

    def test_ground_or_disagreement_excludes_windows(self):
        s = synthetic_samples()
        normal = len(airborne_windows(s))
        a = s[7]
        s[7] = Sample(a.elapsed_us, a.sphere_cm_s, a.capsule_cm_s, a.world, a.pawn, False)
        a = s[30]
        s[30] = Sample(a.elapsed_us, a.sphere_cm_s, a.capsule_cm_s + 80, a.world, a.pawn, True)
        self.assertLess(len(airborne_windows(s)), normal)

    def test_context_switch_excludes_window(self):
        s = synthetic_samples()
        a = s[7]
        s[7] = Sample(a.elapsed_us, a.sphere_cm_s, a.capsule_cm_s, 3, a.pawn, True)
        self.assertEqual(len(airborne_windows(s)), len(airborne_windows(synthetic_samples())) - 1)

    def test_insufficient_data_fails(self):
        with self.assertRaises(ValueError):
            fit_samples(synthetic_samples()[:100])

    def test_reject_duplicate_and_nonfinite(self):
        row = dict(elapsed_us="5", sphere_velocity_z="10", capsule_velocity_z="10",
                   world_index="1", pawn_index="2", valid="1", grounded="0", fly="0")
        with self.assertRaises(ValueError):
            samples_from_rows([row, row])
        row["sphere_velocity_z"] = "nan"
        with self.assertRaises(ValueError):
            samples_from_rows([row])


if __name__ == "__main__":
    unittest.main()
