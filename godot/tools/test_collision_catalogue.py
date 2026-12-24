import math
import unittest
from catalogue import Level,matrix
from collision_catalogue import transformed_vertex,level_collision,quat_matrix,round_outer_vertices

class CollisionTests(unittest.TestCase):
    def test_quaternion_and_scale(self):
        q={'Z': math.sqrt(0.5),'W':math.sqrt(0.5)}
        e={'Transform':{'Rotation':q,'Scale3D':{'X':2,'Y':1,'Z':1},'Translation':{'X':10}}}
        p=transformed_vertex({'X':1,'Y':0,'Z':0},e,matrix({}),(100,200,300))
        self.assertEqual(p,(110,202,300))
    def test_invalid_quaternion(self):
        with self.assertRaises(ValueError):quat_matrix({'W':0})
    def test_explicit_no_collision(self):
        L=Level('Test',[{'Type':'SplineMeshComponent','Name':'Mesh','Properties':{'BodyInstance':{'CollisionProfileName':'NoCollision'}}},{'Type':'BodySetup','Name':'Body','Outer':{'ObjectPath':'Game/Test.0','ObjectName':"SplineMeshComponent'Test:Mesh'"},'Properties':{'AggGeom':{'ConvexElems':[{'VertexData':[]} ]}}}]);m,p,s,u,st=level_collision(L,True);self.assertEqual(len(s),0);self.assertEqual(u['explicit_no_collision_body'],1);self.assertEqual(st['ConvexElems'],1)
    def test_world_transform_and_validation_status(self):
        verts=[{'X':0,'Y':0,'Z':0},{'X':1,'Y':0,'Z':0},{'X':0,'Y':1,'Z':0},{'X':0,'Y':0,'Z':1}]
        L=Level('Test',[{'Type':'SplineMeshComponent','Name':'Mesh','Properties':{'RelativeLocation':{'X':10,'Y':20,'Z':30},'StaticMesh':{'ObjectName':"StaticMesh'Block'",'ObjectPath':'Game/Block.2'}}},{'Type':'BodySetup','Name':'Body','Outer':{'ObjectPath':'Game/Test.0','ObjectName':"SplineMeshComponent'Test:Mesh'"},'Properties':{'AggGeom':{'ConvexElems':[{'VertexData':verts,'IndexData':[0,1,2]}]}}}]);m,p,s,u,st=level_collision(L,True);self.assertEqual(m['Game/Block'],1);self.assertEqual(s[0]['vertices_cm'][3],(10,20,31));self.assertFalse(s[0]['validated']);self.assertEqual(len(level_collision(L,False)[2]),0)

    def test_round_outer_bounds_nonuniform_scale(self):
        shape={'Center':{'X':1,'Y':2,'Z':3},'Radius':2,'Length':8,'RestOffset':.5}
        pts=round_outer_vertices(shape,'SphylElems',matrix({'RelativeScale3D':{'X':2,'Y':3,'Z':1}}),(10,20,30))
        self.assertAlmostEqual(min(x[0] for x in pts),12-13.0001)
        self.assertAlmostEqual(max(x[1] for x in pts),26+19.5001)
        self.assertAlmostEqual(max(x[2] for x in pts),33+6.5001)

    def test_round_inclusion_is_optional_and_has_no_faces(self):
        shapes=[{'Center':{'X':0,'Y':0,'Z':0},'Radius':5},
                {'Center':{'X':0},'Radius':10,'CollisionEnabled':'ECollisionEnabled::NoCollision'},
                {'Center':{'X':0},'Radius':-1}]
        L=Level('Test',[{'Type':'SplineMeshComponent','Name':'Mesh','Properties':{}},
          {'Type':'BodySetup','Name':'Body','Outer':{'ObjectPath':'Game/Test.0','ObjectName':"SplineMeshComponent'Test:Mesh'"},
           'Properties':{'AggGeom':{'SphereElems':shapes}}}])
        self.assertEqual(len(level_collision(L,True)[2]),0)
        _,_,candidates,unresolved,_=level_collision(L,True,include_round_bounds=True)
        self.assertEqual(len(candidates),1)
        self.assertEqual(candidates[0]['indices'],[])
        self.assertFalse(candidates[0]['validated'])
        self.assertEqual(unresolved['explicit_no_collision_element'],1)
        self.assertEqual(unresolved['invalid_round_shape'],1)

if __name__=='__main__':unittest.main()
