import tempfile
from pathlib import Path
import unittest

from analyze_native_capture import analyze, read_capture
from test_calibration_diagnostics import rows
from test_pad_attempt_report import sequence


class CaptureIntakeTests(unittest.TestCase):
    def test_historical_capture_preserves_vertical_fit(self):
        r=analyze(rows(False))
        self.assertEqual(r["vertical_calibration"]["status"],"historical_wall_clock_only")
        self.assertTrue(r["vertical_calibration"]["wall_clock_fit_available"])
        self.assertEqual(r["pad_attempts"]["status"],"not_available")
        self.assertFalse(r["native_substeps_verified"])

    def test_pad_only_capture_keeps_independent_result(self):
        data=[]
        for f in sequence():
            data.append({"tick":str(f.tick),"elapsed_us":str(f.us),"world_index":str(f.world),"pawn_index":str(f.pawn),
                         "valid":"1","native_jump_valid":"1","native_jump_down":str(int(f.jump)),"input_focused":"1",
                         "bouncing":str(int(f.bouncing)),"grounded":str(int(f.grounded)),"fly":"0","wings":"0",
                         "location_z":str(f.z),"sphere_velocity_z":str(f.vz),"capsule_velocity_z":str(f.vz),
                         "physics_details_valid":"1","world_dt_s":".01","sphere_mass_kg":"300","capsule_mass_kg":"76",
                         "gravity_force":"2600","gravity_error_scale":"1","floor_normal_z":"1"})
        r=analyze(data)
        self.assertFalse(r["vertical_calibration"]["wall_clock_fit_available"])
        self.assertEqual(r["vertical_calibration"]["sphere_mass_kg_median"],300)
        self.assertEqual(len(r["pad_attempts"]["accepted_episodes"]),1)
        self.assertEqual(r["pad_attempts"]["accepted_episodes"][0]["native_jump_edge_offset_ms"],[-10.])
        self.assertEqual(r["capture"]["world_pawn_transitions"],0)
        self.assertFalse(r["native_route_certified"])

    def test_invalid_module_does_not_invent_observations(self):
        r=analyze([{"valid":"1","elapsed_us":"100"}])
        self.assertEqual(r["vertical_calibration"]["status"],"not_available")
        self.assertEqual(r["pad_attempts"]["status"],"not_available")
        self.assertEqual(r["capture"]["valid_rows"],1)

    def test_duplicate_or_truncated_csv_rejected(self):
        with tempfile.TemporaryDirectory() as d:
            p=Path(d)/"capture.csv"
            for text in ("tick,tick\n1,2\n","tick,valid\n1\n","tick,valid\n1,1,1\n"):
                p.write_text(text)
                with self.assertRaises(ValueError):read_capture(p)


if __name__=="__main__":unittest.main()
