import unittest
from dataclasses import replace
from pad_attempt_report import Frame, inspect, parse

def sequence():
    # 10ms frames; bounce rises at tick 30; apex at 70.
    return [Frame(i,10000*i,1,1,True,30<=i<45,29<=i<34,True,
                  i<30, max(0, min(i-30,40))*25., 300. if 30<=i<70 else -10.)
            for i in range(100)]

class TestPadAttemptReport(unittest.TestCase):
    def test_observed_edge_and_apex(self):
        r=inspect(sequence())
        self.assertFalse(r["same_pad_verified"])
        e=r["accepted_episodes"][0]
        self.assertEqual(e["native_jump_edge_offset_ms"],[-10.])
        self.assertEqual(e["observed_apex_gain_m"],10.)
    def test_no_edge_vs_held(self):
        frames=sequence()
        self.assertEqual(inspect([replace(f,jump=False) for f in frames])["accepted_episodes"][0]["mode"],"no_observed_jump")
        self.assertEqual(inspect([replace(f,jump=True) for f in frames])["accepted_episodes"][0]["mode"],"held_without_edge")
    def test_missing_frame_and_transition(self):
        frames=sequence()
        for bad in (frames[:30]+frames[31:], [replace(f,pawn=2) if f.tick==45 else f for f in frames]):
            self.assertFalse(inspect(bad)["accepted_episodes"])
    def test_no_apex_or_second_bounce(self):
        frames=sequence()
        self.assertFalse(inspect(frames[:65])["accepted_episodes"])
        self.assertEqual(inspect([replace(f,bouncing=True) if f.tick==60 else f for f in frames])["rejected"]["second_bounce"],1)
    def test_later_jump_rejected(self):
        frames=sequence()
        self.assertEqual(inspect([replace(f,jump=True) if f.tick==55 else f for f in frames])["rejected"]["later_jump"],1)
    def test_anonymous_local_comparison_and_body_deltas(self):
        base=[replace(f,jump=False,x=1000.,y=-2500.,capsule_vz=500. if f.tick>=31 else 0.,ground_component=99) for f in sequence()]
        edge=[replace(f,tick=f.tick+100,us=f.us+1_000_000,x=1030.,y=-2480.,z=f.z*1.2,ground_component=99) for f in sequence()]
        report=inspect(base+edge)
        self.assertFalse(report["same_pad_verified"])
        self.assertTrue(report["sample_deltas_are_not_impulse_measurements"])
        self.assertEqual(len(report["accepted_episodes"]),2)
        a,b=report["accepted_episodes"]
        self.assertEqual(a["local_comparison_group"],b["local_comparison_group"])
        self.assertEqual(a["largest_observed_sphere_vz_gain"]["delta_cm_s"],310.)
        self.assertEqual(a["largest_observed_capsule_vz_gain"],{"delta_cm_s":500.,"offset_ms":10.,"sample_interval_ms":10.})
        self.assertIsNone(b["largest_observed_capsule_vz_gain"])
        self.assertEqual(report["local_comparisons"][0]["observed_median_difference_m"],2.)
        self.assertNotIn("anchor",report["local_comparisons"][0])

    def test_different_position_component_and_identity_separated(self):
        base=[replace(f,x=10.,y=20.,ground_component=5) for f in sequence()]
        runs=[base]
        for j,fields in enumerate([{"x":200.},{"ground_component":6},{"world":2}],1):
            runs.append([replace(f,tick=f.tick+100*j,us=f.us+1_000_000*j,**fields) for f in base])
        r=inspect([f for run in runs for f in run])
        self.assertEqual(len(r["local_comparisons"]),4)
        self.assertEqual([x["local_comparison_group"] for x in r["accepted_episodes"]],[1,2,3,4])

    def test_nonfinite_or_legacy_rejected(self):
        r=dict(tick="1",elapsed_us="1",world_index="1",pawn_index="1",location_z="nan",sphere_velocity_z="0")
        with self.assertRaises(ValueError):parse([r])
        r["location_z"]="0"
        with self.assertRaises(KeyError):parse([r])

if __name__=="__main__":unittest.main()
