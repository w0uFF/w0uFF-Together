import math
import unittest
from catalogue import Level,matrix
from collision_catalogue import transformed_vertex,level_collision,quat_matrix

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

if __name__=='__main__':unittest.main()
