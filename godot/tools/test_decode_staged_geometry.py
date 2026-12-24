import hashlib
import json
from pathlib import Path
import sys
import tempfile
import unittest

from decode_staged_geometry import decode_stage, metadata
from geometry_export_audit import AuditError

PACKAGE='ChainedTogether/Content/Fixture/Mesh'


class TestDecodeStage(unittest.TestCase):
    def setUp(self):
        self.temp=tempfile.TemporaryDirectory()
        self.root=Path(self.temp.name)
        self.stage=self.root/'stage';self.stage.mkdir()
        self.out=self.root/'out';self.out.mkdir()
        self.asset=self.stage/(PACKAGE+'.uasset');self.asset.parent.mkdir(parents=True)
        self.asset.write_bytes(b'owner fixture')
        self.mapping=self.root/'map.usmap';self.mapping.write_bytes(b'fixture mapping')
        self.report={'verified_packages':[{'package':PACKAGE,'verified_assets':{'.uasset':13},
                     'asset_sha256':{'.uasset':hashlib.sha256(b'owner fixture').hexdigest()}}]}
        (self.stage/'audit-report.json').write_text(json.dumps(self.report))
        self.decoder=self.root/'decoder.py'

    def tearDown(self):
        self.temp.cleanup()

    def fake(self,roundtrip=True,mutates=False):
        self.decoder.write_text('import sys,json,pathlib\n'
            'assert sys.argv[1]=="--single"\n'
            +('pathlib.Path(sys.argv[2]).write_bytes(b"changed")\n' if mutates else '')
            +'data={"Imports":[{"ObjectName":"BodySetup"}],"Exports":[{"ClassIndex":-1,"Data":[{"Name":"AggGeom"}]},{"ClassIndex":0,"$type":"RawExport"}]}\n'
            'pathlib.Path(sys.argv[4]).write_text(json.dumps(data))\n'
            +f'print("SINGLE_ASSET_DECODE roundtrip={roundtrip} exports=2")\n'
            +f'sys.exit({0 if roundtrip else 3})\n')

    def run_decode(self):
        return decode_stage(self.stage,self.out,Path(sys.executable),self.decoder,self.mapping)

    def test_roundtrip_metadata_without_collision_claim(self):
        self.fake()
        r=self.run_decode(); item=r['package_results'][0]
        self.assertEqual(item['status'],'decoded_binary_equal')
        self.assertTrue(item['input_bytes_unchanged'])
        self.assertEqual(item['body_setup_agggeom_properties'],1)
        self.assertEqual(item['raw_exports'],1)
        self.assertFalse(item['collision_geometry_verified'])
        self.assertFalse(r['native_collision_or_walkability_certified'])

    def test_roundtrip_false_remains_unverified(self):
        self.fake(False)
        item=self.run_decode()['package_results'][0]
        self.assertEqual(item['status'],'decoded_roundtrip_unverified')
        self.assertFalse(item['roundtrip_binary_equal'])

    def test_tampered_staged_asset_rejected_before_decoder(self):
        self.fake()
        self.asset.write_bytes(b'bad')
        with self.assertRaises(AuditError):self.run_decode()
        self.assertEqual(list(self.out.iterdir()),[])

    def test_decoder_mapping_write_detected(self):
        self.fake()
        self.decoder.write_text(self.decoder.read_text().replace('data={"Imports"', 'pathlib.Path(sys.argv[3]).write_bytes(b"changed")\ndata={"Imports"'))
        item=self.run_decode()['package_results'][0]
        self.assertEqual(item['status'],'mapping_integrity_failed')
        self.assertFalse(item['mapping_bytes_unchanged'])
        self.assertFalse(item['roundtrip_binary_equal'])

    def test_decoder_write_detected(self):
        self.fake(mutates=True)
        item=self.run_decode()['package_results'][0]
        self.assertEqual(item['status'],'input_integrity_failed')
        self.assertFalse(item['input_bytes_unchanged'])
        self.assertFalse(item['roundtrip_binary_equal'])


if __name__=='__main__':unittest.main()
