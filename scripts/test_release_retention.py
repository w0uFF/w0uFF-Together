import unittest
from unittest.mock import patch, MagicMock
from release_retention import LEGACY_MANIFEST_NOTICE, ARCHIVED_MANIFEST_NOTICE, migrate_manifest_notice, wait_for_ref_update, commit_text_changes, migrate_links_and_comments, verify_source_checksum, plan, parse_manifest, prove_legacy_selection, verify_row, verified_asset, stable_release, upload_verified, legacy_selector_verified, rewrite_history, require_enable_marker, apply_retention, LEGACY_SELECTORS, ARCHIVE_URL, ENABLE_MARKER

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
    def test_partial_notice_migration_plan_preserves_exact_scope(self):
        old=self.public.replace("WOUFF_UPDATES_V1\n","WOUFF_UPDATES_V1\n"+LEGACY_MANIFEST_NOTICE+"\n")
        new=migrate_manifest_notice(old)
        self.manifests["main"]=self.manifests["release/public"]=old
        expected=plan(self.releases,self.refs,self.manifests,set())
        for a,b in ((new,old),(old,new),(new,new)):
            self.manifests["main"],self.manifests["release/public"]=a,b
            self.assertEqual(plan(self.releases,self.refs,self.manifests,set()),expected)
        self.assertEqual(new,old.replace(LEGACY_MANIFEST_NOTICE,ARCHIVED_MANIFEST_NOTICE))
        self.assertEqual(migrate_manifest_notice(new),new)
        for divergent in (
                new+"# unrelated\n",new+"\n",
                new.replace("\n","\r\n"),
                new.replace("\t9\n","\t09\n"),
                new.replace(row(1)+"\n"+row(2),row(2)+"\n"+row(1)),
                old.replace(LEGACY_MANIFEST_NOTICE,LEGACY_MANIFEST_NOTICE+" "),
                old.replace(LEGACY_MANIFEST_NOTICE,ARCHIVED_MANIFEST_NOTICE+" "),
                old.replace(LEGACY_MANIFEST_NOTICE,LEGACY_MANIFEST_NOTICE+"\n"+LEGACY_MANIFEST_NOTICE)):
            self.manifests["main"],self.manifests["release/public"]=divergent,old
            with self.assertRaisesRegex(ValueError,"Public/main manifests differ"):
                plan(self.releases,self.refs,self.manifests,set())
        self.assertEqual(migrate_manifest_notice(old.replace("\n","\r\n")),new.replace("\n","\r\n"))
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
    def test_verified_asset_hash_and_size(self):
        path=MagicMock()
        path.is_file.return_value=True
        path.stat.return_value.st_size=10
        asset=dict(name="rebuilt-source.zip",size=10,digest="sha256:"+"a"*64)
        with patch("release_retention.hash_file",return_value="a"*64):
            verified_asset(path,asset)
        with patch("release_retention.hash_file",return_value="b"*64):
            with self.assertRaises(ValueError): verified_asset(path,asset)
        asset["size"]=11
        with patch("release_retention.hash_file",return_value="a"*64):
            with self.assertRaises(ValueError): verified_asset(path,asset)
    def test_archive_conflict_never_overwrites(self):
        path=MagicMock(); path.name="dev-36-1-rebuilt-source.zip"
        path.stat.return_value.st_size=10
        existing=dict(name=path.name,size=10,digest="sha256:"+"b"*64)
        with patch("release_retention.hash_file",return_value="a"*64), patch("release_retention.api",return_value={"assets":[existing]}), patch("release_retention.gh") as gh:
            with self.assertRaises(ValueError): upload_verified(path,MagicMock(),{"id":1})
            gh.assert_not_called()
    def test_existing_matching_archive_is_read_back(self):
        path=MagicMock(); path.name="dev-36-1-rebuilt-source.zip"
        path.stat.return_value.st_size=10
        existing=dict(name=path.name,size=10,digest="sha256:"+"a"*64)
        with patch("release_retention.hash_file",return_value="a"*64), patch("release_retention.api",return_value={"assets":[existing]}), patch("release_retention.gh") as gh, patch("release_retention.download",return_value=path) as readback:
            upload_verified(path,MagicMock(),{"id":1})
            gh.assert_not_called()
            readback.assert_called_once()
    def test_archive_metadata_ignores_download_counter_only(self):
        self.releases[0]["assets"][0]["download_count"]=1
        snapshot=stable_release(self.releases[0])
        self.releases[0]["assets"][0]["download_count"]=2
        self.assertEqual(stable_release(self.releases[0]),snapshot)
        self.releases[0]["assets"][0]["size"]=1
        self.assertNotEqual(stable_release(self.releases[0]),snapshot)
    def test_legacy_selector_models(self):
        # C# code fragments use the exact audited policy tokens. Actual nine
        # distinct source blobs were separately checked on all 50 tags.
        asset='internal string AssetUrl { get { return "https://github.com/w0uFF/w0uFF-Together/releases/download/"+Version.ToLowerInvariant()+"/WouffTogether-Setup-"+Version+".exe"; } }'
        for i, policy in enumerate(LEGACY_SELECTORS):
            policy=policy.replace("staticboolNewer","static bool Newer")
            prefix=asset+' const string ManifestUrl="https://raw.githubusercontent.com/w0uFF/w0uFF-Together/'
            suffix='"; release=SelectUpdate(records,installed,build);'
            if i:
                prefix+='release/public/downloads/updates-v1.tsv"; const string DevManifestUrl="https://raw.githubusercontent.com/w0uFF/w0uFF-Together/release/dev/downloads/updates-v1.tsv'
                suffix='"; static Release Identify(List<Release> records,string hash){foreach(var r in records)if(r.DllHash==hash)return r;return null;} release=SelectForInstalled(records,installedRelease,build);'
            else:
                prefix+='main/downloads/updates-v1.tsv'
            code=prefix+suffix+policy+' static string ReadBuild'
            self.assertTrue(legacy_selector_verified(code))
            self.assertFalse(legacy_selector_verified(code.replace("Newer(r,best)","!Newer(r,best)")))
    def test_history_rewrite_exact_tag_only(self):
        source="[one](https://github.com/w0uFF/w0uFF-Together/releases/tag/dev-36-1) [ten](https://github.com/w0uFF/w0uFF-Together/releases/tag/dev-36-10) [asset](https://github.com/w0uFF/w0uFF-Together/releases/download/dev-36-1/file.exe)"
        updated=rewrite_history(source,{tag(1)})
        self.assertIn(ARCHIVE_URL+tag(1)+"-metadata.json",updated)
        self.assertIn("/releases/tag/dev-36-10",updated)
        self.assertIn("/releases/download/dev-36-1/file.exe",updated)
    def test_manifest_line_limit(self):
        with self.assertRaises(ValueError): parse_manifest(manifest(row(1))+"# historical\n"*257)
    def test_enable_marker_requires_exact_content(self):
        for text in ("", "DISABLED\n", ENABLE_MARKER.rstrip(), ENABLE_MARKER+"\n"):
            with patch("release_retention.read_text",return_value=text):
                with self.assertRaises(ValueError): require_enable_marker("main-sha")
        with patch("release_retention.read_text",return_value=ENABLE_MARKER):
            require_enable_marker("main-sha")
    def test_stale_plan_never_locks_or_deletes(self):
        with patch("release_retention.live_snapshot",return_value=({"main":"new"},None,None,None,None)), patch("release_retention.take_lock") as lock, patch("release_retention.gh") as gh:
            with self.assertRaises(ValueError): apply_retention([],expected_main="old")
            lock.assert_not_called()
            gh.assert_not_called()
    def test_disabled_gate_never_locks_or_deletes(self):
        with patch("release_retention.live_snapshot",return_value=({"main":"new"},None,None,None,None)), patch("release_retention.read_text",return_value="DISABLED\n"), patch("release_retention.take_lock") as lock, patch("release_retention.gh") as gh:
            with self.assertRaises(ValueError): apply_retention([],expected_main="new")
            lock.assert_not_called()
            gh.assert_not_called()
    def test_ref_update_waits_only_for_old_head(self):
        with patch("release_retention.read_ref",side_effect=["old","old","new"]) as read, patch("release_retention.time.sleep") as sleep:
            wait_for_ref_update("main","old","new")
            self.assertEqual(read.call_count,3)
            self.assertEqual([x.args[0] for x in sleep.call_args_list],[0.5,1])
        with patch("release_retention.read_ref",side_effect=["old","unexpected","new"]) as read, patch("release_retention.time.sleep"):
            with self.assertRaisesRegex(ValueError,"Unexpected branch head"):
                wait_for_ref_update("main","old","new")
            self.assertEqual(read.call_count,2)
        with patch("release_retention.read_ref",return_value="old") as read, patch("release_retention.time.sleep"):
            with self.assertRaisesRegex(ValueError,"bounded retry"):
                wait_for_ref_update("main","old","new")
            self.assertEqual(read.call_count,6)
    def test_ref_patch_sent_once_despite_delayed_readback(self):
        with patch("release_retention.read_ref",side_effect=["old","old","old","new"]), patch("release_retention.time.sleep"), patch("release_retention.api",side_effect=[{"tree":{"sha":"base"}},{"sha":"tree"},{"sha":"new"},{"object":{"sha":"new"}}]) as api:
            self.assertEqual(commit_text_changes("main","old",{"README.md":"changed"}),"new")
            writes=[c for c in api.call_args_list if c.args[-1]=="PATCH"]
            self.assertEqual(len(writes),1)
            self.assertEqual(writes[0].args,("git/refs/heads/main",{"sha":"new","force":False},"PATCH"))
    def test_partial_migration_resume_preserves_manifest_identity(self):
        old="# Only publicly downloadable, checksum-verified releases with confirmed Steam build compatibility belong here."
        new="# V1 retains historical DLL identities for older launchers. Only the newest compatible candidate for each Steam build is downloadable as an update."
        notice="Corresponding source accompanies public native releases."
        marker="[Historical corresponding source and release metadata](https://github.com/w0uFF/w0uFF-Together/releases/tag/historical-source-archive)."
        refs={"main":"main-migrated","release/public":"public-old","release/dev":"dev-old"}
        original_history="[one](https://github.com/w0uFF/w0uFF-Together/releases/tag/dev-36-1)"
        def read(ref,path):
            if path=="README.md":
                return notice+" "+marker if ref=="main-migrated" else notice
            if path=="docs/DEVELOPMENT_HISTORY.md":
                return rewrite_history(original_history,{tag(1)}) if ref=="main-migrated" else original_history
            return manifest(row(1))+(new if ref=="main-migrated" else old)+"\n"
        with patch("release_retention.read_text",side_effect=read), patch("release_retention.commit_text_changes",side_effect=lambda ref,sha,changes: sha if not changes else ref+"-new") as commit:
            updated=migrate_links_and_comments(refs,{tag(1)})
            self.assertEqual(updated["main"],refs["main"])
            self.assertEqual(commit.call_args_list[0].args[2],{})
            for call in commit.call_args_list[1:]:
                changes=call.args[2]
                self.assertEqual(parse_manifest(changes["downloads/updates-v1.tsv"]),parse_manifest(manifest(row(1))))
                self.assertIn(marker,changes["README.md"])
                self.assertIn(ARCHIVE_URL+tag(1)+"-metadata.json",changes["docs/DEVELOPMENT_HISTORY.md"])
    def test_independent_source_checksum_is_strict(self):
        source=MagicMock()
        digest="a"*64
        source.read_text.return_value=digest+"  rebuilt-source.zip\n"
        verify_source_checksum(source,"sha256:"+digest)
        with self.assertRaises(ValueError):
            verify_source_checksum(source,"sha256:"+"b"*64)
        source.read_text.return_value*=2
        with self.assertRaises(ValueError):
            verify_source_checksum(source,"sha256:"+digest)
    def test_resume_existing_archive_requires_independent_verification(self):
        from contextlib import ExitStack
        tag_name=tag(1)
        original=release(1)
        target=ref(1)["object"]
        refs={"main":"main","release/public":"public","release/dev":"dev","dev/full-reset-lifecycle":"source"}
        snapshot=(refs,self.manifests,[original],[ref(1)],set())
        candidate={"archive_candidates":[tag_name],"archive_blocked":[],"orphan_managed_tags":[]}
        archive={"assets":[{"name":tag_name+"-metadata.json"}]}
        with ExitStack() as stack:
            mocks={}
            for name,kwargs in [
                ("live_snapshot",{"return_value":snapshot}),("plan",{"return_value":candidate}),
                ("require_enable_marker",{}),("require_publication_gate",{}),("take_lock",{}),
                ("release_lock",{}),("read_ref",{"side_effect":lambda ref:refs[ref]}),
                ("archive_history",{"return_value":"history"}),("archive_release",{"return_value":archive}),
                ("verify_legacy_sources",{}),("api",{"side_effect":lambda path:original if path.startswith("releases/") else {"object":target}}),
                ("archive_one",{}),("verify_backup",{"side_effect":ValueError("archive conflict")}),
                ("migrate_links_and_comments",{}),("gh",{})]:
                mocks[name]=stack.enter_context(patch("release_retention."+name,**kwargs))
            with self.assertRaisesRegex(ValueError,"archive conflict"):
                apply_retention([],expected_main="main")
            mocks["archive_one"].assert_not_called()
            mocks["verify_backup"].assert_called_once_with(original,target,"history",archive)
            mocks["migrate_links_and_comments"].assert_not_called()
            mocks["gh"].assert_not_called()
            mocks["release_lock"].assert_called_once_with("main")
    def test_draft_never_archived(self):
        self.releases[1]["draft"]=True
        p=plan(self.releases,self.refs,self.manifests,set())
        self.assertIn(tag(1),p["retain"])

if __name__=="__main__": unittest.main()
