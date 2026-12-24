import math,unittest
from air_control_lab import step_air,projection_limit,shuffle_recovery

class AirControlTests(unittest.TestCase):
    def test_limit_mapped_to_vertical_descent(self):
        self.assertEqual(projection_limit(0),550)
        self.assertEqual(projection_limit(-5000),1000)
        self.assertEqual(projection_limit(-2750),775)
    def test_alignment_is_blocked_above_limit(self):
        r=step_air(700,0,0,1,0,1/240)
        self.assertFalse(r.accelerated)
        self.assertEqual((r.vx,r.vy),(700,0))
    def test_perpendicular_preserves_existing_momentum(self):
        r=step_air(700,0,0,0,1,1/240)
        self.assertTrue(r.accelerated)
        self.assertEqual(r.vx,700)
        self.assertGreater(math.hypot(r.vx,r.vy),700)
    def test_gate_allows_exact_equality(self):
        r=step_air(550,0,0,1,0,.01)
        self.assertTrue(r.accelerated)
        self.assertEqual(r.vx,570)
    def test_no_input_does_not_replace_velocity(self):
        r=step_air(700,500,-1000,0,0,.01)
        self.assertEqual((r.vx,r.vy),(700,500))
    def test_shuffle_curve(self):
        self.assertEqual(shuffle_recovery(0),0)
        self.assertEqual(shuffle_recovery(.625),.5)
        self.assertEqual(shuffle_recovery(1.25),1)
        self.assertFalse(step_air(0,0,0,1,0,.01,0).accelerated)
    def test_nonfinite_rejected(self):
        with self.assertRaises(ValueError):step_air(float('nan'),0,0,1,0,.01)
        with self.assertRaises(ValueError):projection_limit(0,2)

if __name__=='__main__':unittest.main()
