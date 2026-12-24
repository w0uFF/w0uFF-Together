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
    def test_nonfinite_or_legacy_rejected(self):
        r=dict(tick="1",elapsed_us="1",world_index="1",pawn_index="1",location_z="nan",sphere_velocity_z="0")
        with self.assertRaises(ValueError):parse([r])
        r["location_z"]="0"
        with self.assertRaises(KeyError):parse([r])

if __name__=="__main__":unittest.main()
