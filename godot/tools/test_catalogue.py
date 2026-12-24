import math
import unittest
from catalogue import Level, matrix, mul


def ref(i, name, level='Test'):
    return {'ObjectPath': f'Game/{level}.{i}', 'ObjectName': f"SceneComponent'{level}:PersistentLevel.{name}'"}

class CatalogueTests(unittest.TestCase):
    def test_yaw_and_pitch(self):
        a=mul(matrix({'RelativeRotation':{'Yaw':90}}),(1,0,0)); self.assertAlmostEqual(a[0],0);self.assertAlmostEqual(a[1],1)
        a=mul(matrix({'RelativeRotation':{'Pitch':90}}),(1,0,0));self.assertAlmostEqual(a[2],1)
    def test_parent_transform_and_rescue_target(self):
        objects=[{'Name':'Root','Properties':{'RelativeLocation':{'X':100,'Y':200,'Z':300},'RelativeRotation':{'Yaw':90}}}]
        for name,x in [('Arrow',0),('Sphere1',10),('Sphere2',20),('Sphere3',30),('Sphere',40)]:
            objects.append({'Name':name,'Properties':{'AttachParent':ref(0,'Root'),'RelativeLocation':{'X':x}}})
        objects.append({'Type':'BP_RescuePoint_C','Name':'Rescue','Properties':{'RootComponent':ref(0,'Root'),**{n:ref(i,n) for i,n in enumerate(['Arrow','Sphere1','Sphere2','Sphere3','Sphere'],1)}}})
        row=list(Level('Test',objects).items())[0]
        self.assertAlmostEqual(row['rescue_yaw_deg'],90)
        for i,p in enumerate(row['native_input_candidates_cm']):
            self.assertAlmostEqual(p[0],100);self.assertAlmostEqual(p[1],210+i*10);self.assertAlmostEqual(p[2],320)
        self.assertFalse(row['validated'])
    def test_reject_cross_package(self):
        with self.assertRaises(ValueError):Level('Test',[{'Name':'Root'}]).index(ref(0,'Root','Other'))
    def test_cycle(self):
        with self.assertRaises(ValueError):Level('Test',[{'Name':'Root','Properties':{'AttachParent':ref(0,'Root')}}]).transform(0)

if __name__=='__main__': unittest.main()
