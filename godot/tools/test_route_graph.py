import unittest
from route_graph import goal_candidates


def graph():
    faces=[{"centre_cm":p} for p in [(0,0,0),(100,0,0),(100,100,0),(200,0,0),(0,0,500)]]
    edges=[[(1,1.0),(2,1.2),(4,2.0)],[(3,1.0),(0,1.0)],[(3,1.2)],[],[]]
    return faces,edges


class RouteGraphTests(unittest.TestCase):
    def test_explicit_goal_not_highest_dead_end(self):
        faces,edges=graph()
        r=goal_candidates(faces,edges,(0,0,0),(200,0,0),anchor_radius_cm=10)
        self.assertEqual(r["status"],"candidate_graph_paths")
        self.assertEqual([x["face_ids"] for x in r["routes"]],[[0,1,3],[0,2,3]])
        self.assertEqual(r["routes"][0]["model_arc_cost_s"],2.)
        self.assertFalse(r["native_route_certified"])

    def test_missing_coverage_has_no_routes(self):
        faces,edges=graph()
        r=goal_candidates(faces,edges,(0,0,0),(200,0,0),missing_geometry=1)
        self.assertEqual(r["status"],"coverage_incomplete")
        self.assertEqual(r["routes"],[])

    def test_unreachable_and_missing_anchor(self):
        faces,edges=graph()
        r=goal_candidates(faces,edges,(0,0,0),(5000,0,0),anchor_radius_cm=10)
        self.assertEqual(r["status"],"missing_start_or_goal_anchor")
        r=goal_candidates(faces,edges,(200,0,0),(0,0,0),anchor_radius_cm=10)
        self.assertEqual(r["status"],"no_screened_graph_path")

    def test_start_goal_overlap_and_budget(self):
        faces,edges=graph()
        r=goal_candidates(faces,edges,(0,0,0),(0,0,0),anchor_radius_cm=10)
        self.assertEqual(r["status"],"overlapping_anchor_neighborhoods")
        r=goal_candidates(faces,edges,(0,0,0),(200,0,0),anchor_radius_cm=10,expansion_budget=1)
        self.assertEqual(r["status"],"search_budget_exhausted")

    def test_invalid_edges_and_multiple_start_anchors(self):
        faces,edges=graph()
        bad=[list(e) for e in edges];bad[0].append((1,-1.0))
        with self.assertRaises(ValueError):goal_candidates(faces,bad,(0,0,0),(200,0,0))
        r=goal_candidates(faces,edges,(50,0,0),(200,0,0),anchor_radius_cm=60)
        self.assertEqual(r["routes"][0]["face_ids"],[1,3])
        self.assertEqual(r["routes"][0]["start_anchor_gap_cm"],50.)

if __name__=="__main__":unittest.main()
