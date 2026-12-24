import unittest
from surface_candidates import top_faces,region_faces,optimistic_time,build_reachability,candidate_path

def box(x=0,z=0,profile="BlockAll"):
    v=[[x+a,b,z+c] for a,b,c in [(0,0,0),(200,0,0),(200,200,0),(0,200,0),(0,0,100),(200,0,100),(200,200,100),(0,200,100)]]
    # Intentionally reverse winding on one top triangle.
    return {"vertices_cm":v,"indices":[0,1,2,0,2,3,4,5,6,4,7,6,0,4,5,0,5,1,1,5,6,1,6,2,2,6,7,2,7,3,3,7,4,3,4,0],"profile":profile}

class SurfaceTests(unittest.TestCase):
    def test_outward_top_face_merges_two_triangles(self):
        f=top_faces(box())
        self.assertEqual(len(f),1)
        for actual,expected in zip(f[0]["centre_cm"],(100.,100.,100.)):self.assertAlmostEqual(actual,expected)
        self.assertAlmostEqual(f[0]['projected_support_radius_cm'],100)
        self.assertAlmostEqual(f[0]['area_cm2'],40000)
        self.assertFalse(f[0]['validated'])
    def test_nonblocking_profile_excluded(self):
        self.assertEqual(top_faces(box(profile="Trigger")),[])
    def test_inadequate_support(self):
        self.assertEqual(top_faces(box(),min_support_cm=101),[])
    def test_region_limits(self):
        f,n=region_faces([box(),box(x=10000)],(100,100,100),500)
        self.assertEqual(n,1);self.assertEqual(len(f),1)
    def test_ballistic_vertical_and_horizontal_limits(self):
        self.assertIsNone(optimistic_time((0,0,0),(0,0,1000)))
        self.assertIsNone(optimistic_time((0,0,0),(10000,0,0)))
        self.assertGreater(optimistic_time((0,0,0),(200,0,100)),0)
    def test_reject_distant_start(self):
        f,_=region_faces([box()],(100,100,100),500)
        self.assertEqual(candidate_path(f,build_reachability(f),(100,100,1500)),[])
    def test_route_uses_multi_jump_candidate(self):
        f,_=region_faces([box(),box(x=300,z=150),box(x=600,z=300),box(x=300,z=1000)],(100,100,100),2000)
        edges=build_reachability(f)
        route=candidate_path(f,edges,(100,100,100))
        self.assertEqual(route,[0,1,2])
        self.assertTrue(all(not f[i]["validated"] for i in route))

if __name__=="__main__":unittest.main()
