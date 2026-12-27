import json, os, struct, tempfile, unittest, zipfile
from unittest.mock import patch
from pathlib import Path
import sdk_update as u

def fixture():
    files={p:b"// placeholder\n" for p in u.REQUIRED}
    files["SDK.hpp"]=b"// ChainedTogether\n"
    files["SDK/Basic.hpp"]=b"""namespace Offsets {
constexpr int32 GObjects = 0x3000;
constexpr int32 GWorld = 0x3100;
constexpr int32 AppendString = 0x1100;
constexpr int32 ProcessEvent = 0x1200;
constexpr int32 ProcessEventIdx = 0x4D;
constexpr int32 GNames = 0;
constexpr int32 FindFunctionChecked = 0x1300;
}"""
    fields=[f"static_assert(offsetof({c}, {m}) == 0x10, \"fixture\");" for c,m in (k.split("::") for k in sorted(u.CRITICAL))]
    files["Assertions.inl"]="\n".join(fields).encode()
    return files

def pe(path):
    b=bytearray(512);b[:2]=b"MZ";struct.pack_into("<I",b,60,64)
    b[64:68]=b"PE\0\0";struct.pack_into("<HH",b,68,0x8664,2)
    struct.pack_into("<H",b,84,112);struct.pack_into("<H",b,88,0x20b)
    struct.pack_into("<I",b,144,0x5000)
    for pos,rva,flags in [(200,0x1000,0x60000000),(240,0x3000,0xc0000000)]:
        struct.pack_into("<III",b,pos+8,0x1000,rva,0x1000)
        struct.pack_into("<I",b,pos+36,flags)
    path.write_bytes(b)

class SDKTest(unittest.TestCase):
    def test_roundtrip(self):
        with tempfile.TemporaryDirectory() as d:
            root=Path(d);exe=root/"ChainedTogether-Win64-Shipping.exe";pe(exe)
            old=fixture();new=dict(old)
            new["SDK/Basic.hpp"]=new["SDK/Basic.hpp"].replace(b"GWorld = 0x3100",b"GWorld = 0x3200")
            new["Assertions.inl"]=new["Assertions.inl"].replace(b"offsetof(AGS_Game_C, Timer) == 0x10",b"offsetof(AGS_Game_C, Timer) == 0x14")
            report=u.make_bundle(old,new,exe,"30000000",root/"bundle")
            self.assertEqual(report["changed_globals"]["GWorld"]["new"],0x3200)
            self.assertEqual(report["critical_layout_changes"]["AGS_Game_C::Timer"]["new"],[0x14])
            self.assertEqual(report["pak_status"],"review_required")
            self.assertEqual(u.read_bundle(root/"bundle")[1],new)
            stage_root=root/"reconstruction";sdk=stage_root/"src/Dumper-Test/CppSDK";sdk.mkdir(parents=True)
            for name,data in old.items():
                target=sdk/name;target.parent.mkdir(parents=True,exist_ok=True);target.write_bytes(data)
            with self.assertRaises(u.Blocked):u.stage(root/"bundle",stage_root)
            (stage_root/".sdk-candidate-staging").touch()
            self.assertEqual(u.stage(root/"bundle",stage_root)["steam_build"],"30000000")
            self.assertEqual(u.sdk_tree(sdk),new)
            self.assertEqual((stage_root/"sdk-candidate-build.txt").read_text().strip(),"30000000")
    def test_guardrails(self):
        b=fixture();u.verify_critical(u.layouts(b)[0])
        for path in ["../SDK.hpp","/outside.hpp","C:/file.hpp","SDK\\evil.hpp","payload.exe"]:
            with self.assertRaises(u.Blocked):u.safe_name(path)
        bad=dict(b);bad["SDK/Basic.hpp"]=bad["SDK/Basic.hpp"].replace(b"GWorld = 0x3100",b"GWorld = 0")
        with self.assertRaises(u.Blocked):u.offsets(bad)
        bad=dict(b);bad["Assertions.inl"]=bad["Assertions.inl"].replace(b"offsetof(AGS_Game_C, Timer)",b"offsetof(AGS_Game_C, TimerRenamed)")
        with self.assertRaises(u.Blocked):u.verify_critical(u.layouts(bad)[0])
        fields=u.offsets(b);fields["GWorld"]=0x9000
        with self.assertRaises(u.Blocked):u.verify_rvas(fields,0x5000,[(0x1000,0x2000,0x60000000),(0x3000,0x4000,0xc0000000)])
        fields=u.offsets(b);fields["ProcessEvent"]=0x3100
        with self.assertRaises(u.Blocked):u.verify_rvas(fields,0x5000,[(0x1000,0x2000,0x60000000),(0x3000,0x4000,0xc0000000)])
        with tempfile.TemporaryDirectory() as d:
            root=Path(d);exe=root/"ChainedTogether-Win64-Shipping.exe";pe(exe)
            u.make_bundle(b,b,exe,"30000000",root/"bundle")
            archive=root/"bundle/CppSDK.zip";archive.write_bytes(archive.read_bytes()+b"tamper")
            with self.assertRaises(u.Blocked):u.read_bundle(root/"bundle")
    def test_reparse_points(self):
        class FakeStat:
            st_mode=0o040755
            st_file_attributes=0x400
        with patch.object(Path,"lstat",return_value=FakeStat()):
            with self.assertRaises(u.Blocked):u.sdk_tree(Path("fake-junction"))
        with tempfile.TemporaryDirectory() as d:
            root=Path(d)/"root";root.mkdir()
            outside=Path(d)/"other";outside.mkdir()
            try:(root/"link").symlink_to(outside,target_is_directory=True)
            except OSError:self.skipTest("symlink permissions unavailable")
            with self.assertRaises(u.Blocked):u.sdk_tree(root)
    def test_game_identity(self):
        b=fixture();b["SDK.hpp"]=b"// AnotherGame"
        with self.assertRaises(u.Blocked):u.validate_tree(b)
if __name__=="__main__":unittest.main()
