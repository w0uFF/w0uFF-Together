import unittest
from trajectory_clearance import Bounds, from_candidates, screen_arc, screen_graph, segment_box


def floor_at(x, z=0, source="floor"):
    return Bounds((x-100,-100,z-25),(x+100,100,z),source)


class TrajectoryClearanceTests(unittest.TestCase):
    def test_floor_contact_no_block(self):
        r=screen_arc((0,0,0),(300,0,0),[floor_at(0),floor_at(300,source="landing")])
        self.assertEqual(r.status,"clear_of_tested_bounds")
        self.assertFalse(r.certified_native)
        self.assertGreater(r.tested_bounds,0)

    def test_tall_wall(self):
        wall=Bounds((149,-50,0),(151,50,400),"wall")
        r=screen_arc((0,0,0),(300,0,0),[floor_at(0),floor_at(300),wall])
        self.assertEqual(r.status,"candidate_bounds_blocked")
        self.assertIn("wall",r.blocked_by)

    def test_low_ceiling(self):
        wall=Bounds((100,-10,250),(200,10,260),"ceiling")
        self.assertEqual(screen_arc((0,0,0),(300,0,0),[floor_at(0),floor_at(300),wall]).status,"candidate_bounds_blocked")

    def test_capsule_radius_grazing(self):
        wall=Bounds((149,25,0),(151,30,400),"grazing")
        far=Bounds((149,40,0),(151,45,400),"far")
        self.assertIn("grazing",screen_arc((0,0,0),(300,0,0),[floor_at(0),floor_at(300),wall]).blocked_by)
        self.assertEqual(screen_arc((0,0,0),(300,0,0),[floor_at(0),floor_at(300),far]).status,"clear_of_tested_bounds")

    def test_thin_object_between_samples(self):
        # Continuous segment slab test catches the volume even if neither end is within it.
        self.assertTrue(segment_box((0,0,0),(100,0,0),Bounds((49.9,-1,-1),(50.1,1,1))))
        self.assertFalse(segment_box((0,2,0),(100,2,0),Bounds((49.9,-1,-1),(50.1,1,1))))

    def test_unknown_not_certified(self):
        bounds,unknown=from_candidates([{"profile":"Trigger"},{"vertices_cm":[[0,0,0],[1,1,1]]},{}])
        self.assertEqual(len(bounds),1);self.assertEqual(unknown,1)
        r=screen_arc((0,0,0),(300,0,0),[floor_at(0),floor_at(300)],unknown_bounds=unknown)
        self.assertEqual(r.status,"unknown_geometry")
        self.assertFalse(r.certified_native)

    def test_graph_filters_unknown_or_blocked(self):
        faces=[{"centre_cm":(0,0,0)},{"centre_cm":(300,0,0)}]
        edges=[[(1,1.0)],[]]
        floors=[floor_at(0),floor_at(300)]
        clear,stats=screen_graph(faces,edges,floors)
        self.assertEqual(len(clear[0]),1);self.assertEqual(stats["clear_of_tested_bounds"],1)
        unknown,stats=screen_graph(faces,edges,floors,unknown_bounds=1)
        self.assertEqual(unknown,[[],[]]);self.assertEqual(stats["unknown_geometry"],1)
        blocked,stats=screen_graph(faces,edges,floors+[Bounds((149,-50,0),(151,50,400),"wall")])
        self.assertEqual(blocked,[[],[]]);self.assertEqual(stats["candidate_bounds_blocked"],1)

    def test_insufficient_or_unreachable(self):
        self.assertEqual(screen_arc((0,0,0),(10000,0,0),[floor_at(0)]).status,"unreachable_under_assumptions")
        self.assertEqual(screen_arc((0,0,0),(300,0,0),[]).status,"insufficient_geometry_or_duration")


if __name__=="__main__":unittest.main()
