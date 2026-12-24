import unittest
from vertical_lab import Event, Params, simulate

class VerticalLabTests(unittest.TestCase):
    def test_repeatable(self):
        e=[Event(0,'pad_contact'),Event(2,'jump')];self.assertEqual(simulate(e),simulate(e))
    def test_pad_has_delay(self):
        r=simulate([Event(0,'pad_contact')]);self.assertEqual(r[0][-1],'pad_reset');self.assertEqual(r[3][-1],'pad_impulse')
    def test_order_matters_in_approximation(self):
        between=simulate([Event(0,'pad_contact'),Event(2,'jump')]);after=simulate([Event(0,'pad_contact'),Event(4,'jump')]);self.assertGreater(between[3][3],after[4][3])
    def test_cooldown(self):
        r=simulate([Event(0,'pad_contact'),Event(2,'pad_contact')]);self.assertEqual(sum('pad_reset' in x[-1] for x in r),1)
    def test_invalid_event(self):
        with self.assertRaises(ValueError):simulate([Event(-1,'jump')])

if __name__=='__main__':unittest.main()
