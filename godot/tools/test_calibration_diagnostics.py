import math
import unittest

from calibration_diagnostics import inspect_capture


def rows(detailed=True,time_ratio=2/3):
    result=[]
    dt=1/144
    for i in range(1200):
        wall=i*dt
        world=wall*time_ratio
        velocity=(9000+26000)*math.exp(-0.1*world)-26000
        row=dict(tick=str(i),elapsed_us=str(round(wall*1e6)),
                 sphere_velocity_z=str(velocity),capsule_velocity_z=str(velocity),
                 world_index="1",pawn_index="2",valid="1",grounded="0",fly="0")
        if detailed:
            row.update(physics_details_valid="1",world_dt_s=str(dt*time_ratio),
                       sphere_mass_kg="300",capsule_mass_kg="76",gravity_force="2600",
                       gravity_error_scale="1",floor_normal_z="1")
        result.append(row)
    return result


class CalibrationDiagnosticsTests(unittest.TestCase):
    def test_world_time_distingishes_effective_gravity(self):
        r=inspect_capture(rows())
        self.assertEqual(r["status"],"detailed_observational_fit")
        self.assertAlmostEqual(r["wall_clock_fit"]["gravity_m_s2"],26*2/3,delta=.03)
        self.assertAlmostEqual(r["world_time_gravity_m_s2"],26,delta=.03)
        self.assertAlmostEqual(r["world_to_wall_time_ratio_median"],2/3,delta=.001)
        self.assertAlmostEqual(r["ideal_coupled_vertical_gravity_m_s2_median"],26*300/376)
        self.assertFalse(r["native_substeps_verified"])

    def test_old_csv_remains_valid(self):
        r=inspect_capture(rows(False))
        self.assertEqual(r["status"],"historical_wall_clock_only")
        self.assertEqual(r["detailed_rows"],0)

    def test_invalid_details_not_used(self):
        capture=rows()
        for row in capture:row["sphere_mass_kg"]="nan"
        self.assertEqual(inspect_capture(capture)["detailed_rows"],0)

    def test_short_capture_retains_detail_evidence(self):
        r=inspect_capture(rows()[:10])
        self.assertIsNone(r["wall_clock_fit"])
        self.assertFalse(r["wall_clock_fit_available"])
        self.assertEqual(r["sphere_mass_kg_median"],300)
        self.assertEqual(r["status"],"detailed_but_insufficient_world_time")

    def test_fly_rows_excluded_from_detail_statistics(self):
        capture=rows()[:20]
        for row in capture:row["fly"]="1"
        r=inspect_capture(capture)
        self.assertEqual(r["detailed_rows"],0)
        self.assertIsNone(r["wall_clock_fit"])

    def test_nonconsecutive_ticks_never_used_for_world_fit(self):
        capture=rows()
        for i,row in enumerate(capture):row["tick"]=str(i*2)
        r=inspect_capture(capture)
        self.assertEqual(r["world_time_windows"],0)
        self.assertIsNone(r["wall_clock_fit"])
        self.assertEqual(r["status"],"detailed_but_insufficient_world_time")


if __name__=="__main__":unittest.main()
