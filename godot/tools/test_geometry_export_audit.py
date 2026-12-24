import hashlib
import json
from pathlib import Path
import stat
import tempfile
import unittest
import warnings
import zipfile

from geometry_export_audit import audit, AuditError, SOURCE, read_expected, stage_export

MESH = "ChainedTogether/Content/Fixture/Mesh"
BP = "ChainedTogether/Content/Blueprint/BP_Fixture"
ENGINE = "Engine/Content/BasicShapes/Fixture"
PAK = "ChainedTogether-Windows.pak"
ROOT = PAK[:-4]
EXPECTED = [MESH, BP, ENGINE]


def fixture():
    records = []
    members = {}
    for package in EXPECTED[:2]:
        assets = []
        for ext in (".uasset", ".uexp", ".ubulk") if package == MESH else (".uasset",):
            path = package + ext
            data = ("fixture " + path).encode()
            members[f"{ROOT}/{path}"] = data
            assets.append({"Path":path, "Bytes":len(data), "SHA256":hashlib.sha256(data).hexdigest()})
        records.append({"Package":package, "Archive":PAK, "Assets":assets})
    manifest = {"Source":SOURCE, "SteamBuild":"123456", "Packages":records, "Missing":[ENGINE]}
    members["Map-Package-Inventory.txt"] = (f"{PAK} | ChainedTogether/Content/Maps/Fixture.umap\r\n").encode()
    return manifest, members


class GeometryAuditTest(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.path = Path(self.temp.name) / "export.zip"
        self.manifest, self.members = fixture()

    def tearDown(self):
        self.temp.cleanup()

    def write(self, *, bom=True, windows=False, duplicate=None):
        data = dict(self.members)
        data["manifest.json"] = json.dumps(self.manifest).encode("utf-8-sig" if bom else "utf-8")
        with zipfile.ZipFile(self.path, "w", compression=zipfile.ZIP_DEFLATED) as z:
            for name, value in data.items():
                z.writestr(name.replace("/", "\\") if windows else name, value)
            if duplicate:
                with warnings.catch_warnings():
                    warnings.simplefilter("ignore")
                    z.writestr(*duplicate)

    def rejected(self):
        self.write()
        with self.assertRaises(AuditError):
            audit(self.path, EXPECTED)

    def test_partial_and_bom(self):
        self.write()
        result = audit(self.path, EXPECTED)
        self.assertEqual(result["coverage"], "partial")
        self.assertEqual(result["missing_packages"], [ENGINE])
        self.assertEqual(result["map_inventory_entries"], 1)
        self.assertEqual(len(result["verified_packages"]), 2)
        self.assertFalse(result["build_provenance_verified"])
        self.assertFalse(result["native_walkability_verified"])

    def test_complete_engine_package_and_unknown_build(self):
        path = ENGINE + ".uasset"; data = b"fixture engine"
        self.manifest["Packages"].append({"Package":ENGINE, "Archive":PAK,
            "Assets":[{"Path":path, "Bytes":len(data), "SHA256":hashlib.sha256(data).hexdigest()}]})
        self.members[f"{ROOT}/{path}"] = data
        self.manifest["Missing"] = []
        self.manifest["SteamBuild"] = "Unknown"
        self.write(bom=False, windows=True)
        result = audit(self.path, EXPECTED)
        self.assertEqual(result["coverage"], "complete")
        self.assertEqual(len(result["verified_packages"]), 3)

    def test_hash_tamper(self):
        name = f"{ROOT}/{MESH}.uasset"
        self.members[name] = b"x" * len(self.members[name])
        self.rejected()

    def test_size_mismatch(self):
        self.manifest["Packages"][0]["Assets"][0]["Bytes"] += 1
        self.rejected()

    def test_missing_sidecar(self):
        del self.members[f"{ROOT}/{MESH}.uexp"]
        self.rejected()

    def test_unlisted_member(self):
        self.members["unexpected.txt"] = b"bad"
        self.rejected()

    def test_traversal(self):
        self.members["../unexpected.txt"] = b"bad"
        self.rejected()

    def test_reserved_windows_device_path(self):
        self.members["NUL.uasset"]=b"bad"
        self.rejected()

    def test_mod_archive(self):
        self.manifest["Packages"][0]["Archive"] = "ChainedTogether-Windows_Mod_P.pak"
        self.rejected()

    def test_wrong_package(self):
        self.manifest["Packages"][0]["Package"] = "ChainedTogether/Content/Fixture/Other"
        self.rejected()

    def test_missing_not_accounted_for(self):
        self.manifest["Missing"] = []
        self.rejected()

    def test_duplicate_found_missing(self):
        self.manifest["Missing"] += [MESH]
        self.rejected()

    def test_case_duplicate_member(self):
        name = f"{ROOT}/{MESH}.uasset"
        self.write(duplicate=(name.upper(), self.members[name]))
        with self.assertRaises(AuditError):
            audit(self.path, EXPECTED)

    def test_symlink_member(self):
        self.write()
        with zipfile.ZipFile(self.path, "a") as z:
            entry = zipfile.ZipInfo("unsafe")
            entry.create_system = 3
            entry.external_attr = (stat.S_IFLNK | 0o777) << 16
            z.writestr(entry, "file")
        with self.assertRaises(AuditError):
            audit(self.path, EXPECTED)

    def test_inventory_path(self):
        self.members["Map-Package-Inventory.txt"] = f"{PAK} | ../wrong.umap".encode()
        self.rejected()

    def test_duplicate_json_key(self):
        self.write()
        with zipfile.ZipFile(self.path, "w") as z:
            z.writestr("manifest.json", '{"Source":"x","Source":"y"}')
            z.writestr("Map-Package-Inventory.txt", "")
        with self.assertRaises(AuditError):
            audit(self.path, EXPECTED)

    def test_private_stage_canonical_paths_no_overwrite(self):
        self.write(windows=True)
        parent=Path(self.temp.name)/"private";parent.mkdir()
        one=stage_export(self.path,EXPECTED,parent)
        two=stage_export(self.path,EXPECTED,parent)
        a,b=Path(one["private_stage"]),Path(two["private_stage"])
        self.assertNotEqual(a,b)
        assert a.parent==parent and b.parent==parent
        for path,data in self.members.items():
            if path.startswith(ROOT+"/"):
                self.assertEqual((a/path[len(ROOT)+1:]).read_bytes(),data)
        self.assertTrue((a/"audit-report.json").is_file())
        self.assertFalse((a/(ENGINE+".uasset")).exists())
        self.assertEqual(one["coverage"],"partial")

    def test_failed_stage_rolls_back(self):
        self.members[f"{ROOT}/{BP}.uasset"]=b"tamper"
        self.write()
        parent=Path(self.temp.name)/"private";parent.mkdir()
        with self.assertRaises(AuditError):
            stage_export(self.path,EXPECTED,parent)
        self.assertEqual(list(parent.iterdir()),[])

    def test_request_files_with_bom(self):
        p = Path(self.temp.name) / "paths.txt"
        p.write_text(MESH + "\n" + BP + "\n", encoding="utf-8-sig")
        self.assertEqual(read_expected([p]), [MESH, BP])


if __name__ == "__main__":
    unittest.main()
