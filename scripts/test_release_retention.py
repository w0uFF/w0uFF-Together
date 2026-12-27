import unittest
from release_retention import plan, parse_manifest, prove_legacy_selection, verify_row

def tag(n): return "dev-36-"+str(n)
def row(n,steam=1):
    return f"{tag(n).upper()}\t{steam}\t{n:064x}\t{n+100:064x}\t9"
def manifest(*rows): return "WOUFF_UPDATES_V1\n"+"\n".join(rows)+"\n"
def release(n,draft=False):
    return dict(tag_name=tag(n),draft=draft,assets=[
        dict(name="rebuilt-source.zip",digest="sha256:"+"a"*64,size=100),
        dict(name="d3d12.dll",digest=f"sha256:{n:064x}",size=2),
        dict(name="WouffTogether-Setup-"+tag(n).upper()+".exe",digest=f"sha256:{n+100:064x}",size=9)])
def ref(n): return dict(ref="refs/tags/"+tag(n),object=dict(type="commit",sha=f"{n:040x}"))

class Retention(unittest.TestCase):
    def setUp(self):
        self.public=manifest(*[row(n) for n in (1,2,3,4,5)])
        self.dev=manifest(*[row(n) for n in (1,2,3,4,5,7,9,10,11,12)])
        self.manifests={"main":self.public,"release/public":self.public,"release/dev":self.dev}
        self.releases=[release(n) for n in (3,1,10,2,4,5,6,7,8,9,11,12)]
        self.refs=[ref(n) for n in range(1,14)]
    def test_numeric_public_authority_and_historical_identity(self):
        p=plan(self.releases,self.refs,self.manifests,set())
        self.assertEqual(p["public"],[tag(5),tag(4),tag(3)])
        self.assertEqual(p["dev"],[tag(12),tag(11),tag(10),tag(9),tag(8)])
        self.assertEqual(p["manifest_blocked"],[tag(1),tag(2),tag(7)])
        self.assertEqual(p["unlisted_candidates"],[tag(6)])
        self.assertEqual(p["orphan_managed_tags"],[tag(13)])
        self.assertGreater(p["legacy_selection_cases"],0)
        self.assertFalse(p["deletion_performed"])
    def test_pin_and_unknown_tag_never_candidate(self):
        self.releases.append(dict(tag_name="v1.0",draft=False,assets=[]))
        p=plan(self.releases,self.refs,self.manifests,{tag(1),tag(6)})
        self.assertNotIn(tag(1),p["archive_candidates"])
        self.assertNotIn(tag(6),p["archive_candidates"])
        self.assertEqual(p["unknown_releases"],["v1.0"])
    def test_divergence_refused(self):
        self.manifests["main"]=manifest(row(3))
        with self.assertRaises(ValueError): plan(self.releases,self.refs,self.manifests,set())
    def test_build_head_protected_even_outside_quota(self):
        self.manifests["main"]=self.manifests["release/public"]=manifest(row(1,2),row(2),row(3),row(4),row(5))
        p=plan(self.releases,self.refs,self.manifests,set())
        self.assertIn(tag(1),p["retain"])
    def test_live_asset_mismatch_refused(self):
        self.releases[-1]["assets"][-1]["size"]=8
        with self.assertRaises(ValueError): plan(self.releases,self.refs,self.manifests,set())
    def test_archive_missing_source_or_ref_blocked(self):
        self.releases[1]["assets"].pop(0)
        p=plan(self.releases,self.refs,self.manifests,set())
        self.assertIn(tag(1),p["archive_blocked"])
    def test_legacy_model_refuses_deleted_selected_candidate(self):
        records={c:parse_manifest(s) for c,s in self.manifests.items()}
        with self.assertRaises(ValueError): prove_legacy_selection(records,{tag(5)})
    def test_manifest_duplicate_invalid(self):
        with self.assertRaises(ValueError): parse_manifest(manifest(row(1),row(1)))
    def test_draft_never_archived(self):
        self.releases[1]["draft"]=True
        p=plan(self.releases,self.refs,self.manifests,set())
        self.assertIn(tag(1),p["retain"])

if __name__=="__main__": unittest.main()
