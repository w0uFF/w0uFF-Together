#!/usr/bin/env python3
"""Build a one-file Windows setup with owner-authorized local payload files.

No game PAK bytes belong in GitHub or the public fixture. Run this on the
authorized local private kit, after the exact DLL build is verified.
"""
import argparse, hashlib, io, pathlib, struct, zipfile

FILES = (
    "Install-Wouff-Together.ps1", "Start-Wouff-Profile.ps1",
    "Apply-Wouff-Profile.ps1", "Start-Wouff-Profile.bat",
    "SteamProfileLauncher.cs", "d3d12.dll", "DLLSHA256.txt",
    "PakProfiles/ChainedTogether-Race-1to4-GPT_P.pak",
    "PakProfiles/ChainedTogether-BHop-Strict-Revert-GPT-v03_P.pak",
    "PakProfiles/JnkProd-BHop_P.pak",
)
MAGIC = b"WOUFFV4!"
def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--stub", type=pathlib.Path, required=True)
    parser.add_argument("--kit", type=pathlib.Path, required=True)
    parser.add_argument("--out", type=pathlib.Path, required=True)
    args = parser.parse_args()
    stub = args.stub.read_bytes()
    if not stub.startswith(b"MZ") or stub.endswith(MAGIC):
        raise SystemExit("Expected the plain Windows installer PE.")
    files = {}
    for name in FILES:
        path = args.kit / name
        if not path.is_file() or path.is_symlink():
            raise SystemExit(f"Missing regular file: {name}")
        files[name] = path.read_bytes()
        if not files[name]:
            raise SystemExit(f"Empty payload: {name}")
    expected = files["DLLSHA256.txt"].decode("ascii").strip().lower()
    if hashlib.sha256(files["d3d12.dll"]).hexdigest() != expected:
        raise SystemExit("DLL hash mismatch")
    out = io.BytesIO()
    with zipfile.ZipFile(out, "w", zipfile.ZIP_DEFLATED) as z:
        for name, data in files.items():
            item=zipfile.ZipInfo(name, (1980,1,1,0,0,0))
            item.compress_type=zipfile.ZIP_DEFLATED
            z.writestr(item,data)
    payload=out.getvalue()
    if len(payload)>128*1024*1024:
        raise SystemExit("Payload too large")
    result=stub+payload+hashlib.sha256(payload).digest()+struct.pack("<Q",len(payload))+MAGIC
    with args.out.open("xb") as file:
        file.write(result)
    print("SETUP_SHA256", hashlib.sha256(result).hexdigest())
if __name__=="__main__":
    main()
