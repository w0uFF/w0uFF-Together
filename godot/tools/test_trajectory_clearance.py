import unittest
from trajectory_clearance import Bounds, from_candidates, screen_arc, screen_graph, segment_box, segment_planes, supporting_planes, dot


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

    def test_diagonal_prism_removes_broad_false_positive(self):
        # y-x>=100, while the path is x=y. Their AABBs meet at (200,200).
        shape={"profile":"Custom","vertices_cm":[
            [100,200,0],[100,300,0],[200,300,0],
            [100,200,400],[100,300,400],[200,300,400]],
            "indices":[0,2,5,0,5,3]}
        start=(0,0,0);target=(300,300,0)
        floors=[Bounds((-100,-100,-25),(100,100,0)),Bounds((200,200,-25),(400,400,0))]
        coarse,_=from_candidates([shape])
        refined,_=from_candidates([shape],refine_convex=True)
        self.assertTrue(refined[0].planes)
        self.assertEqual(screen_arc(start,target,floors+coarse).status,"candidate_bounds_blocked")
        self.assertEqual(screen_arc(start,target,floors+refined).status,"clear_of_tested_bounds")
        self.assertEqual(screen_arc(start,target,floors+refined,unknown_bounds=1).status,"unknown_geometry")

    def test_support_plane_enclosure_includes_all_vertices(self):
        verts=[[0,0,0],[10,0,0],[0,10,0],[0,0,10],[100,100,-100]]
        planes=supporting_planes(verts,[0,1,2])
        self.assertTrue(planes)
        for n,d in planes:
            self.assertTrue(all(dot(n,v)<=d+1e-9 for v in verts))
        for v in verts:
            self.assertTrue(segment_planes(tuple(v),tuple(v),planes,26,85,0))

    def test_capsule_and_sagitta_margins(self):
        # Horizontal face needs radius; vertical face needs full half-height.
        horizontal=((1.0,0.0,0.0),0.0)
        top=((0.0,0.0,1.0),0.0)
        self.assertTrue(segment_planes((25,0,0),(25,1,0),[horizontal],26,85,0))
        self.assertFalse(segment_planes((27,0,0),(27,1,0),[horizontal],26,85,0))
        self.assertTrue(segment_planes((0,0,85.05),(1,0,85.05),[top],26,85,.1))
        self.assertFalse(segment_planes((0,0,85.05),(1,0,85.05),[top],26,85,0))

    def test_multi_plane_clip_and_malformed_fallback(self):
        planes=[((1.,0.,0.),0.),((-1.,0.,0.),0.)]
        self.assertTrue(segment_planes((-100,0,0),(100,0,0),planes,26,85,0))
        self.assertFalse(segment_planes((40,0,0),(100,0,0),planes,26,85,0))
        shape={"vertices_cm":[[0,0,0],[1,0,0],[0,1,0],[0,0,1]],"indices":[0,1,99]}
        bounds,unknown=from_candidates([shape],refine_convex=True)
        self.assertEqual(unknown,0)
        self.assertEqual(bounds[0].planes,())

    def test_insufficient_or_unreachable(self):
        self.assertEqual(screen_arc((0,0,0),(10000,0,0),[floor_at(0)]).status,"unreachable_under_assumptions")
        self.assertEqual(screen_arc((0,0,0),(300,0,0),[]).status,"insufficient_geometry_or_duration")


if __name__=="__main__":unittest.main()
