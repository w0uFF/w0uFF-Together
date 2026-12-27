#!/usr/bin/env python3
"""Chained Together SDK preparation only. Never installs binaries or publishes."""
from __future__ import annotations
import argparse, hashlib, json, os, re, shutil, stat, struct, tempfile, zipfile
from pathlib import Path, PurePosixPath

APP_ID = 2567870
BASE_BUILD = "27499314"
DUMPER_REV = "a028f65f6250cf8408f5afb84aa6e3221bce93b4"
MAX_BYTES = 512 * 1024 * 1024
MAX_FILES = 12000
REQUIRED = {
    "SDK.hpp", "Assertions.inl", "SDK/Basic.hpp", "SDK/Engine_classes.hpp",
    "SDK/GS_Game_classes.hpp", "SDK/BP_Character_classes.hpp",
    "SDK/PC_Game_classes.hpp", "SDK/CustomGI_classes.hpp",
    "SDK/PS_Game_classes.hpp", "SDK/W_Lobby_classes.hpp",
}
GLOBALS = ("GObjects", "GWorld", "AppendString", "ProcessEvent", "ProcessEventIdx")
OPTIONAL_GLOBALS = ("GNames", "FindFunctionChecked")
CRITICAL = {
    "TUObjectArray::NumElements", "UObject::VTable", "UObject::Index",
    "UWorld::PersistentLevel", "UWorld::OwningGameInstance",
    "UGameInstance::LocalPlayers", "UPlayer::PlayerController",
    "ABP_Character_C::Capsule", "ABP_Character_C::Sphere", "ABP_Character_C::FlyMode",
    "AGS_Game_C::Timer", "AGS_Game_C::InitialCountdown", "AGS_Game_C::GameBegun",
    "AGS_Game_C::CharactersAreAttached", "AGS_Game_C::Selected_Game_Mode",
    "AGS_Game_C::IsRaceScoreFinalised", "AGS_Game_C::IsResetting",
    "AGS_Game_C::bHasPassedEndCinematic", "AGS_Game_C::EndCinematicAlreadyLaunched",
}
HEX = r"0x[0-9A-Fa-f]+"
class Blocked(ValueError): pass

def sha(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()

def file_sha(path: Path) -> str:
    with path.open("rb") as f: return hashlib.file_digest(f, "sha256").hexdigest()

def safe_name(name: str) -> str:
    p = PurePosixPath(name)
    if not name or p.is_absolute() or "\\" in name or ":" in name or ".." in p.parts or name != p.as_posix():
        raise Blocked(f"Unsafe SDK path: {name}")
    if any(part.endswith((" ",".")) or re.fullmatch(r"(?i)(?:CON|PRN|AUX|NUL|COM[1-9]|LPT[1-9])(?:\..*)?",part) or any(ord(ch)<32 for ch in part) for part in p.parts):
        raise Blocked(f"Unsafe Windows SDK path: {name}")
    if not (p.suffix.lower() in {".hpp", ".h", ".cpp", ".inl", ".c"} or name == "SDKTest.py"):
        raise Blocked(f"Unexpected SDK file: {name}")
    return name

def reject_link(path: Path):
    info=path.lstat()
    if stat.S_ISLNK(info.st_mode) or getattr(info,"st_file_attributes",0)&getattr(stat,"FILE_ATTRIBUTE_REPARSE_POINT",0x400):
        raise Blocked(f"SDK contains a link or reparse point: {path.name}")
    return info

def sdk_tree(root: Path) -> dict[str, bytes]:
    if not stat.S_ISDIR(reject_link(root).st_mode): raise Blocked("Expected a regular CppSDK directory")
    real_root=root.resolve(strict=True)
    result={};total=0;pending=[root]
    while pending:
        parent=pending.pop()
        for p in sorted(parent.iterdir()):
            info=reject_link(p)
            if not p.resolve(strict=True).is_relative_to(real_root):raise Blocked("SDK path escapes root")
            if stat.S_ISDIR(info.st_mode):
                pending.append(p);continue
            if not stat.S_ISREG(info.st_mode):raise Blocked("Non-regular SDK entry")
            name=safe_name(p.relative_to(root).as_posix())
            total+=info.st_size
            if total>MAX_BYTES or len(result)>=MAX_FILES:raise Blocked("SDK exceeds limits")
            data=p.read_bytes()
            if len(data)!=info.st_size:raise Blocked("SDK file changed while reading")
            result[name]=data
    validate_tree(result)
    return result

def validate_tree(tree: dict[str, bytes]):
    if not REQUIRED <= tree.keys(): raise Blocked("Missing SDK files: "+", ".join(sorted(REQUIRED-tree.keys())))
    if not re.search(r"(?im)^\s*//\s*ChainedTogether\s*$", decode(tree["SDK.hpp"])):
        raise Blocked("SDK does not identify Chained Together")
    if len({n.casefold() for n in tree}) != len(tree): raise Blocked("Case-colliding SDK paths")
    if len(tree) > MAX_FILES or sum(map(len,tree.values())) > MAX_BYTES: raise Blocked("SDK exceeds limits")

def decode(data): return data.decode("utf-8-sig")

def normalize_known_duplicate(tree):
    """Repair only the reviewed historical duplicate; preserve layout assertions."""
    p="SDK/PC_Game_parameters.hpp"; a="Assertions.inl"
    if p not in tree:return []
    text=decode(tree[p]); assertions=decode(tree[a])
    old="Temp_real_Variable_1"; new=old+"__sdk_06C8"
    old_assert=f'static_assert(offsetof(PC_Game_C_ExecuteUbergraph_PC_Game, {old}) == 0x0006C8, "Member \'PC_Game_C_ExecuteUbergraph_PC_Game::{old}\' has a wrong offset!");'
    low=f"offsetof(PC_Game_C_ExecuteUbergraph_PC_Game, {old}) == 0x000050"
    if assertions.count(old_assert)!=1 or low not in assertions or new in assertions:
        return []
    pattern=r"(?m)^([^\n]*\bdouble\s+)Temp_real_Variable_1(;[^\n]*// 0x06C8\(0x0008\)[^\n]*)$"
    updated,n=re.subn(pattern,lambda m:m.group(1)+new+m.group(2),text)
    if n!=1: raise Blocked("Known duplicate declaration has changed; inspect it")
    tree[p]=updated.encode("utf-8")
    tree[a]=assertions.replace(old_assert,old_assert.replace(old,new)).encode("utf-8")
    return ["Reviewed historical PC_Game duplicate at 0x06C8"]

def offsets(tree):
    basic=decode(tree["SDK/Basic.hpp"])
    block=re.search(r"\bnamespace\s+Offsets\s*\{([^}]+)\}",basic,re.DOTALL)
    if not block: raise Blocked("Missing generated Offsets namespace")
    found={}
    for name,value in re.findall(r"\b(?:constexpr|const)\s+(?:\w+::)*\w+\s+(\w+)\s*=\s*("+HEX+r"|\d+)\s*;",block.group(1)):
        if name in found: raise Blocked(f"Duplicate global {name}")
        found[name]=int(value,0)
    missing=[n for n in GLOBALS if n not in found or found[n]<=0]
    if missing: raise Blocked("Missing/zero required offsets: "+", ".join(missing))
    if not 0 < found["ProcessEventIdx"] < 1024: raise Blocked("ProcessEvent index outside expected bounds")
    return found

def layouts(tree):
    text=decode(tree["Assertions.inl"])
    fields={}
    for cls,member,value in re.findall(r"offsetof\(\s*([^,()]+)\s*,\s*([^,()]+)\s*\)\s*==\s*("+HEX+r")",text):
        fields.setdefault(cls.strip()+"::"+member.strip(),set()).add(int(value,16))
    sizes={}
    for cls,value in re.findall(r"sizeof\(\s*([^,()]+)\s*\)\s*==\s*("+HEX+r")",text):
        sizes.setdefault(cls.strip(),set()).add(int(value,16))
    return fields,sizes

def verify_critical(fields):
    absent=sorted(k for k in CRITICAL if k not in fields or len(fields[k])!=1)
    if absent: raise Blocked("Critical layout missing or ambiguous: "+", ".join(absent))

def pe_sections(path):
    # Read headers only; the owned game executable never enters the bundle.
    with path.open("rb") as f:
        dos=f.read(64)
        if len(dos)!=64 or dos[:2]!=b"MZ":raise Blocked("Game executable is not PE")
        f.seek(struct.unpack_from("<I",dos,60)[0]); pe=f.read(24)
        if len(pe)!=24 or pe[:4]!=b"PE\0\0":raise Blocked("Invalid PE signature")
        machine,n=struct.unpack_from("<HH",pe,4)
        opt_size=struct.unpack_from("<H",pe,20)[0]
        if machine!=0x8664 or not 1<=n<=96 or not 64<=opt_size<=4096:raise Blocked("Expected x64 PE")
        optional=f.read(opt_size)
        if len(optional)!=opt_size or struct.unpack_from("<H",optional,0)[0]!=0x20b:raise Blocked("Expected PE32+")
        image_size=struct.unpack_from("<I",optional,56)[0]
        sections=[]
        for _ in range(n):
            sec=f.read(40)
            if len(sec)!=40:raise Blocked("Truncated PE section table")
            virtual_size,rva,raw_size=struct.unpack_from("<III",sec,8)
            flags=struct.unpack_from("<I",sec,36)[0]
            sections.append((rva,rva+max(virtual_size,raw_size),flags))
    return image_size,sections

def verify_rvas(global_offsets, image_size, sections):
    for key in (*GLOBALS,*OPTIONAL_GLOBALS):
        if key=="ProcessEventIdx":continue
        value=global_offsets.get(key,0)
        if not value and key in OPTIONAL_GLOBALS:continue
        if not 0 < value < image_size: raise Blocked(f"{key} is outside game image")
        flag=0x20000000 if key in {"AppendString","ProcessEvent","FindFunctionChecked"} else 0x40000000
        if not any(start<=value<end and flags&flag for start,end,flags in sections):
            raise Blocked(f"{key} does not resolve to an expected PE section")

def tree_digest(tree):
    digest=hashlib.sha256()
    for name,data in sorted(tree.items()):
        digest.update(name.encode()+b"\0"+hashlib.sha256(data).digest())
    return digest.hexdigest()

def make_bundle(old,new,exe,build_id,out):
    if not re.fullmatch(r"[1-9]\d{0,14}",build_id):raise Blocked("Invalid Steam build ID")
    if exe.name.lower()!="chainedtogether-win64-shipping.exe":raise Blocked("Wrong game executable")
    repairs=normalize_known_duplicate(new)
    before,after=offsets(old),offsets(new)
    old_fields,old_sizes=layouts(old);new_fields,new_sizes=layouts(new)
    verify_critical(old_fields);verify_critical(new_fields)
    image_size,sections=pe_sections(exe);verify_rvas(after,image_size,sections)
    def changes(a,b):
        return {k:{"old":sorted(a.get(k,set())),"new":sorted(b.get(k,set()))}
            for k in sorted(a.keys()|b.keys()) if a.get(k)!=b.get(k)}
    changed=changes(old_fields,new_fields);sizes=changes(old_sizes,new_sizes)
    report={
        "schema":1,"app_id":APP_ID,"steam_build":build_id,"baseline_build":BASE_BUILD,
        "dumper_commit":DUMPER_REV,"game_exe_sha256":file_sha(exe),
        "image_size":image_size,"sections":sections,"sdk_tree_sha256":tree_digest(new),
        "baseline_sdk_tree_sha256":tree_digest(old),"offsets":after,
        "changed_globals":{k:{"old":before.get(k),"new":after.get(k)}
                           for k in sorted(before.keys()|after.keys()) if before.get(k)!=after.get(k)},
        "critical_layout_changes":{k:v for k,v in changed.items() if k in CRITICAL},
        "changed_field_count":len(changed),"changed_size_count":len(sizes),
        "known_repairs":repairs,"state":"candidate_only",
        "pak_status":"review_required" if build_id!=BASE_BUILD else "same_steam_build",
    }
    out.mkdir(parents=True,exist_ok=False)
    archive=out/"CppSDK.zip"
    with zipfile.ZipFile(archive,"w",compression=zipfile.ZIP_DEFLATED,compresslevel=6) as z:
        for name,data in sorted(new.items()):
            info=zipfile.ZipInfo(name,(1980,1,1,0,0,0));info.compress_type=zipfile.ZIP_DEFLATED
            z.writestr(info,data)
    report["sdk_zip_sha256"]=file_sha(archive)
    (out/"candidate.json").write_text(json.dumps(report,indent=2,sort_keys=True)+"\n",encoding="utf-8")
    (out/"layout-diff.json").write_text(json.dumps({"fields":changed,"sizes":sizes},indent=2)+"\n",encoding="utf-8")
    return report

def read_bundle(bundle):
    report=json.loads((bundle/"candidate.json").read_text(encoding="utf-8"))
    archive=bundle/"CppSDK.zip"
    if report.get("schema")!=1 or report.get("app_id")!=APP_ID or report.get("state")!="candidate_only":
        raise Blocked("Invalid candidate manifest")
    if report.get("baseline_build")!=BASE_BUILD or not re.fullmatch(r"[1-9]\d{0,14}",str(report.get("steam_build",""))):
        raise Blocked("Invalid candidate build identity")
    if report.get("dumper_commit")!=DUMPER_REV or not re.fullmatch(r"[0-9a-f]{64}",report.get("game_exe_sha256","")):
        raise Blocked("Invalid capture provenance")
    if archive.stat().st_size>MAX_BYTES or file_sha(archive)!=report.get("sdk_zip_sha256"):
        raise Blocked("SDK archive digest mismatch")
    with zipfile.ZipFile(archive) as z:
        infos=z.infolist()
        if len(infos)>MAX_FILES or sum(i.file_size for i in infos)>MAX_BYTES:raise Blocked("SDK archive exceeds limits")
        tree={}
        for i in infos:
            name=safe_name(i.filename)
            if i.is_dir() or name in tree or (i.external_attr>>16)&0o170000==0o120000:
                raise Blocked("Invalid SDK archive entry")
            tree[name]=z.read(i)
    validate_tree(tree)
    if tree_digest(tree)!=report.get("sdk_tree_sha256") or offsets(tree)!=report.get("offsets"):
        raise Blocked("SDK content does not match manifest")
    fields,_=layouts(tree);verify_critical(fields)
    verify_rvas(report["offsets"],report["image_size"],report["sections"])
    return report,tree

def stage(bundle, root):
    report,tree=read_bundle(bundle)
    if not (root/".sdk-candidate-staging").is_file():raise Blocked("Only a marked disposable reconstruction can be staged")
    sdk_paths=list((root/"src").glob("Dumper-*/CppSDK"))
    if len(sdk_paths)!=1:raise Blocked("Expected one reconstructed SDK")
    sdk=sdk_paths[0]
    if tree_digest(sdk_tree(sdk))!=report["baseline_sdk_tree_sha256"]:
        raise Blocked("Reconstructed SDK does not match the reviewed baseline")
    with tempfile.TemporaryDirectory(dir=root.parent,prefix="sdk-stage-") as tmp:
        tmp=Path(tmp); replacement=tmp/"new"; replacement.mkdir()
        for name,data in tree.items():
            dest=replacement/name;dest.parent.mkdir(parents=True,exist_ok=True);dest.write_bytes(data)
        backup=tmp/"old";sdk.rename(backup)
        try: replacement.rename(sdk)
        except BaseException:
            backup.rename(sdk);raise
    (root/"sdk-candidate-build.txt").write_text(report["steam_build"]+"\n",encoding="ascii")
    return report

def cli():
    p=argparse.ArgumentParser(description=__doc__);sub=p.add_subparsers(dest="action",required=True)
    c=sub.add_parser("prepare")
    for arg in ("old-sdk","new-sdk","game-exe","output"):c.add_argument("--"+arg,required=True,type=Path)
    c.add_argument("--build-id",required=True)
    c=sub.add_parser("verify");c.add_argument("--bundle",required=True,type=Path)
    c=sub.add_parser("stage");c.add_argument("--bundle",required=True,type=Path);c.add_argument("--root",required=True,type=Path)
    a=p.parse_args()
    try:
        if a.action=="prepare":r=make_bundle(sdk_tree(a.old_sdk),sdk_tree(a.new_sdk),a.game_exe,a.build_id,a.output)
        elif a.action=="verify":r,_=read_bundle(a.bundle)
        else:r=stage(a.bundle,a.root)
        print(f"{r['state']}: Steam {r['steam_build']}; {len(r['changed_globals'])} global changes, {r['changed_field_count']} layout changes. PAKs: {r['pak_status']}.")
    except (Blocked,OSError,ValueError,KeyError,zipfile.BadZipFile) as exc:
        p.exit(2,f"SDK update blocked: {exc}\n")
if __name__=="__main__":cli()
