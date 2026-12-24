import unittest
from vertical_lab import Event, Params, simulate, should_probe_trampoline, jump_trace_accepts

class VerticalLabTests(unittest.TestCase):
    def test_repeatable(self):
        e=[Event(0,'pad_contact'),Event(2,'jump')];self.assertEqual(simulate(e),simulate(e))
    def test_pad_has_delay(self):
        r=simulate([Event(0,'pad_contact')]);self.assertEqual(r[0][-1],'pad_reset');self.assertEqual(r[3][-1],'pad_impulse')
    def test_order_matters_in_approximation(self):
        between=simulate([Event(0,'pad_contact'),Event(2,'jump')]);after=simulate([Event(0,'pad_contact'),Event(4,'jump')]);self.assertGreater(between[3][3],after[4][3])
    def test_cooldown(self):
        r=simulate([Event(0,'pad_contact'),Event(2,'pad_contact')]);self.assertEqual(sum('pad_reset' in x[-1] for x in r),1)
    def test_fall_probe_gate_strict(self):
        self.assertFalse(should_probe_trampoline(-200,locally_controlled=True))
        self.assertTrue(should_probe_trampoline(-201,locally_controlled=True))
        self.assertFalse(should_probe_trampoline(-201,locally_controlled=False))
        self.assertFalse(should_probe_trampoline(-201,locally_controlled=True,dead=True))
        self.assertFalse(should_probe_trampoline(-201,locally_controlled=True,climbing=True))
    def test_jump_trace_gate(self):
        self.assertTrue(jump_trace_accepts(blocking=True,initial_overlap=False,impact_normal_z=.71))
        self.assertFalse(jump_trace_accepts(blocking=True,initial_overlap=True,impact_normal_z=1))
        self.assertFalse(jump_trace_accepts(blocking=False,initial_overlap=False,impact_normal_z=1))
        self.assertFalse(jump_trace_accepts(blocking=True,initial_overlap=False,impact_normal_z=.69))
    def test_trace_force_must_be_explicit(self):
        with self.assertRaises(ValueError):simulate([Event(24,'trace_pad_contact')])
    def test_trace_case_uses_interface_return_times_three(self):
        p=Params(trace_query_force_cm_s=1000)
        rows=simulate([Event(24,'trace_pad_contact')],p)
        self.assertEqual(rows[24][-1],'trace_pad_reset')
        self.assertEqual(rows[27][-1],'pad_impulse')
        self.assertAlmostEqual(rows[27][3],3000-3*2600/240)
    def test_trace_rejected_before_falling_threshold(self):
        rows=simulate([Event(0,'trace_pad_contact')],Params(trace_query_force_cm_s=1000))
        self.assertEqual(rows[0][-1],'trace_rejected')
        self.assertFalse(any('pad_impulse' in r[-1] for r in rows))
    def test_invalid_event(self):
        with self.assertRaises(ValueError):simulate([Event(-1,'jump')])

if __name__=='__main__':unittest.main()
