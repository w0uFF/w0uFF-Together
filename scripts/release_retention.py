#!/usr/bin/env python3
"""Read-only retention plan; optional verified archive preparation. Never deletes."""
import argparse
import base64
import hashlib
import json
import os
import pathlib
import re
import subprocess
import tempfile
import zipfile

REPO = "w0uFF/w0uFF-Together"
CHANNELS = ("main", "release/public", "release/dev")
MANIFEST = "downloads/updates-v1.tsv"
ARCHIVE_TAG = "historical-source-archive"
ARCHIVE_BRANCH = "archive/release-history"
TAG = re.compile(r"dev-([0-9]{1,6})-([0-9]{1,6})$")
HASH = re.compile(r"[a-f0-9]{64}$")
ASSET = re.compile(r"[A-Za-z0-9._-]+$")
REF_PATTERN = re.compile(r"(?<![A-Za-z0-9])dev-[0-9]+-[0-9]+(?![0-9])", re.I)


def number(tag):
    m = TAG.fullmatch(tag)
    if not m:
        raise ValueError(f"Unmanaged tag {tag}")
    return tuple(map(int, m.groups()))


def require(condition, message):
    if not condition:
        raise ValueError(message)


def parse_manifest(text):
    lines = text.splitlines()
    require(bool(lines) and lines[0] == "WOUFF_UPDATES_V1", "Invalid manifest header")
    rows = []
    by_tag = set()
    hashes = {}
    for line in lines[1:]:
        if not line.strip() or line.startswith("#"):
            continue
        row = line.split("\t")
        require(len(row) == 5, "Invalid manifest row")
        tag, steam, dll, setup, size = row
        require(tag == tag.upper() and TAG.fullmatch(tag.lower()) and steam.isdigit()
                and HASH.fullmatch(dll) and HASH.fullmatch(setup)
                and size.isdigit() and 0 < int(size) <= 64 * 1024 * 1024, "Invalid manifest fields")
        tag = tag.lower()
        require((tag, steam) not in by_tag, "Duplicate manifest row")
        by_tag.add((tag, steam))
        require(hashes.setdefault(dll, tag) == tag, "Ambiguous installed DLL")
        rows.append(dict(tag=tag, steam=steam, dll=dll, setup=setup, size=int(size)))
    require(rows, "Empty manifest")
    return rows


def prove_legacy_selection(records, retained):
    """Model the checked-in C# V1 SelectForInstalled; identity rows stay intact."""
    count=0
    for channel,rows in records.items():
        identity_rows=rows+(records["release/dev"] if channel=="release/public" else [])
        for installed in identity_rows:
            for steam in {r["steam"] for r in rows}:
                eligible=[r for r in rows if r["steam"]==steam and number(r["tag"])>number(installed["tag"])]
                best=max(eligible,key=lambda r:number(r["tag"]),default=None)
                if best:
                    require(best["tag"] in retained,"Legacy selection could target a retired asset")
                count+=1
    return count


def by_name(release):
    assets = release["assets"]
    names = {a["name"]: a for a in assets}
    require(len(names) == len(assets), "Duplicate asset names")
    return names


def verify_row(row, release):
    if release is None or release["draft"]:
        return False
    a = by_name(release)
    dll = a.get("d3d12.dll", {})
    setup = a.get("WouffTogether-Setup-" + row["tag"].upper() + ".exe", {})
    return (dll.get("digest") == "sha256:" + row["dll"]
            and setup.get("digest") == "sha256:" + row["setup"]
            and setup.get("size") == row["size"])


def pins_from_text(text):
    return {m.group().lower() for m in REF_PATTERN.finditer(text)}


def plan(releases, refs, manifests, pins):
    require(manifests["main"] == manifests["release/public"], "Public/main manifests differ")
    records = {c:parse_manifest(manifests[c]) for c in CHANNELS}
    by_tag = {r["tag_name"]:r for r in releases}
    require(len(by_tag) == len(releases), "Duplicate release tags")
    managed = {t:r for t,r in by_tag.items() if TAG.fullmatch(t)}
    targets = {x["ref"].removeprefix("refs/tags/"):x["object"] for x in refs if x["ref"].startswith("refs/tags/")}
    public = {row["tag"] for row in records["release/public"]}
    actual_public = sorted((t for t in public if t in managed and not managed[t]["draft"]), key=number, reverse=True)
    actual_dev = sorted((t for t,r in managed.items() if t not in public and not r["draft"]), key=number, reverse=True)
    keep_public, keep_dev = actual_public[:3], actual_dev[:5]
    keep = set(keep_public + keep_dev) | set(pins)
    all_rows = {row["tag"] for items in records.values() for row in items}
    latest_by_steam = {}
    for channel, rows in records.items():
        heads = {}
        for row in rows:
            steam = row["steam"]
            if steam not in heads or number(row["tag"]) > number(heads[steam]["tag"]):
                heads[steam] = row
        heads["manifest_tail"] = rows[-1]
        for row in heads.values():
            require(verify_row(row, by_tag.get(row["tag"])), f"Live compatible update missing/mismatched: {channel} {row['tag']}")
            keep.add(row["tag"])
        latest_by_steam[channel] = {k:v["tag"] for k,v in heads.items()}
    for tag, release in managed.items():
        if release["draft"] or release.get("immutable"):
            keep.add(tag)
    require(set(keep_public + keep_dev) <= targets.keys(), "Retained release missing tag ref")
    retired = sorted(set(managed)-keep,key=number)
    orphan_tags = sorted({t for t in targets if TAG.fullmatch(t)}-set(managed)-keep-set(all_rows),key=number)
    # Historical V1 identities cannot be pruned without stranding old installs.
    # No release with a manifest entry is deletion-ready. Archive candidates
    # are still safe to prepare; never interpret them as an approved delete list.
    blocked_manifest = sorted(set(retired)&all_rows,key=number)
    candidate_unlisted = sorted(set(retired)-all_rows,key=number)
    archive_blocked = []
    for t in retired:
        r = managed[t]
        source = by_name(r).get("rebuilt-source.zip")
        if not source or not str(source.get("digest","")).startswith("sha256:") or t not in targets or targets[t]["type"]!="commit":
            archive_blocked.append(t)
    return dict(public=keep_public,dev=keep_dev,retain=sorted(keep,key=number),
                pins=sorted(pins,key=number),latest_by_steam=latest_by_steam,
                archive_candidates=retired,archive_blocked=archive_blocked,
                manifest_blocked=blocked_manifest,unlisted_candidates=candidate_unlisted,
                orphan_managed_tags=orphan_tags,unknown_releases=sorted(set(by_tag)-set(managed)),
                legacy_selection_cases=prove_legacy_selection(records, keep),deletion_performed=False)


def gh(*args, input=None, check=True):
    return subprocess.run(["gh",*args], input=input, text=True, capture_output=True, check=check)


def api(path, payload=None, method=None):
    cmd = ["api", f"repos/{REPO}/{path}"]
    if method:
        cmd += ["--method",method]
    if payload is not None:
        cmd += ["--input","-"]
    return json.loads(gh(*cmd,input=json.dumps(payload) if payload is not None else None).stdout)


def pages(path):
    return json.loads(gh("api","--paginate","--slurp",f"repos/{REPO}/{path}").stdout)


def read_ref(ref):
    return api("git/ref/heads/"+ref)["object"]["sha"]


def read_text(ref,path):
    x=api(f"contents/{path}?ref={ref}")
    return base64.b64decode(x["content"]).decode("utf-8")


def live_snapshot(extra_pins):
    require(os.environ.get("GITHUB_REPOSITORY",REPO).lower()==REPO.lower(),"Wrong repository")
    refs = {c:read_ref(c) for c in CHANNELS+("dev/full-reset-lifecycle",)}
    manifests = {c:read_text(refs[c],MANIFEST) for c in CHANNELS}
    pins = set(extra_pins)
    for c in CHANNELS:
        pins.update(pins_from_text(read_text(refs[c],"README.md")))
    # Current package inputs are authoritative pins, not arbitrary title dates.
    workflow = read_text(refs["release/dev"],".github/workflows/package-dev-candidate.yml")
    pins.update(pins_from_text(workflow))
    workflow_refs = ("main","release/dev","dev/full-reset-lifecycle")
    for ref in workflow_refs:
        files=api(f"contents/.github/workflows?ref={refs[ref]}")
        for f in files:
            if f["type"]=="file" and f["name"].endswith((".yaml",".yml")):
                pins.update(pins_from_text(read_text(refs[ref],f["path"])))
    releases = [r for page in pages("releases?per_page=100") for r in page]
    tagrefs = [r for page in pages("git/matching-refs/tags/dev-?per_page=100") for r in page]
    require(refs=={c:read_ref(c) for c in refs},"Live branches changed during snapshot")
    return refs,manifests,releases,tagrefs,pins


def hash_file(path):
    with open(path,"rb") as f:
        return hashlib.file_digest(f,"sha256").hexdigest()


def verified_asset(path, asset):
    require(path.is_file() and ASSET.fullmatch(asset["name"]) and
            path.stat().st_size==asset["size"] and
            asset.get("digest")=="sha256:"+hash_file(path),f"Asset hash/size mismatch: {asset['name']}")


def download(tag, asset, directory):
    require(ASSET.fullmatch(asset["name"]), "Unsafe asset name")
    gh("release","download",tag,"--repo",REPO,"--pattern",asset["name"],"--dir",str(directory))
    path=directory/asset["name"]
    verified_asset(path,asset)
    return path


def archive_history(targets, initial):
    # A chain of small two-parent commits links every original target without
    # storing any ZIP in the repository. Never force-update the archive ref.
    result=gh("api",f"repos/{REPO}/git/ref/heads/{ARCHIVE_BRANCH}",check=False)
    if result.returncode:
        require("HTTP 404" in result.stderr,"Cannot establish archive history ref")
        api("git/refs",{"ref":"refs/heads/"+ARCHIVE_BRANCH,"sha":initial},"POST")
    head=read_ref(ARCHIVE_BRANCH)
    for target in targets:
        require(target["type"]=="commit","Annotated tag needs explicit archival")
        ancestry=api("compare/"+target["sha"]+"..."+head)["status"]
        if ancestry in ("ahead","identical"):
            continue
        tree=api("git/commits/"+head)["tree"]["sha"]
        new=api("git/commits",{"message":"Preserve release history "+target["sha"],
                "tree":tree,"parents":[head,target["sha"]]},"POST")["sha"]
        require(read_ref(ARCHIVE_BRANCH)==head,"Concurrent history update")
        api("git/refs/heads/"+ARCHIVE_BRANCH,{"sha":new,"force":False},"PATCH")
        require(read_ref(ARCHIVE_BRANCH)==new,"Archive ref update failed")
        head=new
    for target in targets:
        require(api("compare/"+target["sha"]+"..."+head)["status"] in ("ahead","identical"),"Archive reachability failed")
    return head


def stable_release(release):
    # Download counters are volatile and must not make an identical backup conflict.
    data={k:v for k,v in release.items() if k not in ("assets","reactions")}
    data["assets"]=[{k:v for k,v in a.items() if k not in ("download_count",)} for a in release["assets"]]
    return data


def archive_release(history):
    result=gh("release","view",ARCHIVE_TAG,"--repo",REPO,"--json","isDraft,isPrerelease,tagName",check=False)
    if result.returncode:
        require("release not found" in result.stderr.lower() or "http 404" in result.stderr.lower(),"Cannot establish archive release")
        gh("release","create",ARCHIVE_TAG,"--repo",REPO,"--target",history,
           "--prerelease","--latest=false","--title","Historical source archive",
           "--notes","Corresponding source for retired builds, original release metadata and archived PAKs. Not an installer or update channel.")
        result=gh("release","view",ARCHIVE_TAG,"--repo",REPO,"--json","isDraft,isPrerelease,tagName")
    data=json.loads(result.stdout)
    require(not data["isDraft"] and data["isPrerelease"],"Archive is not a published prerelease")
    return api("releases/tags/"+ARCHIVE_TAG)


def upload_verified(path, directory, archive):
    name=path.name
    expected={"name":name,"size":path.stat().st_size,"digest":"sha256:"+hash_file(path)}
    current=by_name(api("releases/"+str(archive["id"]))).get(name)
    if current is None:
        gh("release","upload",ARCHIVE_TAG,str(path),"--repo",REPO)
        current=by_name(api("releases/"+str(archive["id"]))).get(name)
    require(current is not None and current["size"]==expected["size"] and current.get("digest")==expected["digest"],"Archive conflict or upload mismatch: "+name)
    # Read back actual bytes, not just metadata.
    downloaded=download(ARCHIVE_TAG,current,directory)
    verified_asset(downloaded,expected)
    return expected


def archive_one(release, target, archive, history_ref):
    tag=release["tag_name"]
    require(TAG.fullmatch(tag) and target["type"]=="commit","Unsupported tag type")
    current=api("git/ref/tags/"+tag)["object"]
    require(current==target,"Tag target changed")
    # Reachability proof: archive history ref must be prepared and fast-forwarded
    # by maintenance before this step. No source ZIP blobs in Git history.
    comparison=api("compare/"+target["sha"]+"..."+history_ref)
    require(comparison["status"] in ("ahead","identical"),"Commit not reachable from archive history ref")
    with tempfile.TemporaryDirectory() as d:
        root=pathlib.Path(d); source=root/"original";source.mkdir()
        upload=root/"upload";upload.mkdir()
        verify=root/"readback";verify.mkdir()
        assets=by_name(release)
        names=["rebuilt-source.zip"]
        if "SHA256SUMS.txt" in assets:
            names.append("SHA256SUMS.txt")
        # Preserve every PAK variation by content hash, deduplicated across releases.
        names.extend(n for n in assets if n.lower().endswith(".pak"))
        preserved=[]
        for name in names:
            asset=assets[name]
            path=download(tag,asset,source)
            if name=="rebuilt-source.zip":
                with zipfile.ZipFile(path) as z:
                    require(z.testzip() is None,"Corrupt source ZIP")
            unique=(tag+"-"+name) if not name.lower().endswith(".pak") else (hash_file(path)+"-"+name)
            destination=upload/unique
            path.rename(destination)
            preserved.append(upload_verified(destination,verify,archive))
        metadata=upload/(tag+"-metadata.json")
        metadata.write_text(json.dumps({"release":stable_release(release),"tag_target":target,"archive_assets":preserved},
                                       indent=2,sort_keys=True)+"\n",encoding="utf-8")
        upload_verified(metadata,verify,archive)
        print("Verified archive:",tag,flush=True)


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--pin",action="append",default=[],help="Explicit additional managed release pin")
    parser.add_argument("--archive-tag",action="append",default=[],help="Prepare a specific candidate archive; never delete")
    args=parser.parse_args()
    require(all(TAG.fullmatch(t) for t in args.pin+args.archive_tag),"Invalid managed release tag")
    refs,manifests,releases,tagrefs,pins=live_snapshot(args.pin)
    result=plan(releases,tagrefs,manifests,pins)
    print(json.dumps(result,indent=2))
    if args.archive_tag:
        require(set(args.archive_tag)<=set(result["archive_candidates"])-set(result["archive_blocked"]),"Requested archive is not eligible")
        targets={x["ref"].removeprefix("refs/tags/"):x["object"] for x in tagrefs}
        history=archive_history([targets[t] for t in args.archive_tag],refs["main"])
        archive=archive_release(history)
        by_tag={r["tag_name"]:r for r in releases}
        for tag in args.archive_tag:
            require(refs=={c:read_ref(c) for c in refs},"Live branches changed; stop")
            require(stable_release(api("releases/tags/"+tag))==stable_release(by_tag[tag]),"Release changed; rerun plan")
            archive_one(by_tag[tag],targets[tag],archive,history)

if __name__=="__main__":
    main()
