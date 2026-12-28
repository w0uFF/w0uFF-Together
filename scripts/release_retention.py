#!/usr/bin/env python3
"""Read-only retention plan by default; explicitly gated archival and retirement."""
import argparse
import base64
import hashlib
import json
import os
import pathlib
import re
import subprocess
import tempfile
import time
import zipfile

REPO = "w0uFF/w0uFF-Together"
CHANNELS = ("main", "release/public", "release/dev")
MANIFEST = "downloads/updates-v1.tsv"
ARCHIVE_TAG = "historical-source-archive"
ARCHIVE_BRANCH = "archive/release-history"
LOCK_BRANCH = "maintenance/release-retention-lock"
LEGACY_PATH = "next/overlay/profile/v4/SteamProfileLauncher.cs"
POLICY_GROUP = "wouff-release-maintenance"
ENABLE_PATH = "scripts/release-retention-enabled"
ENABLE_MARKER = "WOUFF_RELEASE_RETENTION_V1\n"
LEGACY_MANIFEST_NOTICE = "# Only publicly downloadable, checksum-verified releases with confirmed Steam build compatibility belong here."
ARCHIVED_MANIFEST_NOTICE = "# V1 retains historical DLL identities for older launchers. Only the newest compatible candidate for each Steam build is downloadable as an update."
# Exact whitespace/comment-normalized C# selectors verified on all 50
# historical V1 tags, not heuristics based on release name/date.
LEGACY_SELECTORS = ["staticboolNewer(Releasecandidate,Releasecurrent){returncandidate.Major>current.Major||(candidate.Major==current.Major&&candidate.Minor>current.Minor);}staticReleaseSelectUpdate(List<Release>releases,stringinstalledHash,stringbuild){if(!IsHash(installedHash)||String.IsNullOrEmpty(build))returnnull;Releaseinstalled=null,best=null;foreach(varrinreleases)if(r.DllHash==installedHash)installed=r;if(installed==null)returnnull;foreach(varrinreleases)if(r.Build==build&&Newer(r,installed)&&(best==null||Newer(r,best)))best=r;returnbest;}","staticboolNewer(Releasecandidate,Releasecurrent){returncandidate.Major>current.Major||(candidate.Major==current.Major&&candidate.Minor>current.Minor);}staticReleaseSelectUpdate(List<Release>releases,stringinstalledHash,stringbuild){if(!IsHash(installedHash)||String.IsNullOrEmpty(build))returnnull;returnSelectForInstalled(releases,Identify(releases,installedHash),build);}staticReleaseSelectForInstalled(List<Release>releases,Releaseinstalled,stringbuild){if(installed==null||String.IsNullOrEmpty(build))returnnull;Releasebest=null;foreach(varrinreleases)if(r.Build==build&&Newer(r,installed)&&(best==null||Newer(r,best)))best=r;returnbest;}"]
LEGACY_ASSET = '+Version.ToLowerInvariant()+"/WouffTogether-Setup-"+Version+".exe"'
HISTORY_LINK = re.compile(r"(?:https://github\.com/w0uFF/w0uFF-Together/)?releases/tag/(dev-[0-9]+-[0-9]+)(?![0-9])",re.I)
DOWNLOAD_LINK = re.compile(r"releases/download/(dev-[0-9]+-[0-9]+)(?![0-9])",re.I)
ARCHIVE_URL = "https://github.com/w0uFF/w0uFF-Together/releases/download/"+ARCHIVE_TAG+"/"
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
    require(len(text)<=65536 and len(text.split("\n"))<=257,"V1 launcher manifest size limit exceeded")
    require(bool(lines) and lines[0] == "WOUFF_UPDATES_V1", "Invalid manifest header")
    rows = []
    by_tag = set()
    hashes = {}
    versions = {}
    for line in lines[1:]:
        if not line.strip() or line.startswith("#"):
            continue
        row = line.split("\t")
        require(len(row) == 5, "Invalid manifest row")
        tag, steam, dll, setup, size = row
        require(tag == tag.upper() and TAG.fullmatch(tag.lower()) and re.fullmatch(r"[1-9][0-9]{0,11}",steam)
                and HASH.fullmatch(dll) and HASH.fullmatch(setup)
                and size.isdigit() and 0 < int(size) <= 64 * 1024 * 1024, "Invalid manifest fields")
        tag = tag.lower()
        require((tag, steam) not in by_tag, "Duplicate manifest row")
        by_tag.add((tag, steam))
        require(hashes.setdefault(dll, tag) == tag, "Ambiguous installed DLL")
        require(versions.setdefault(tag,(dll,setup,size))==(dll,setup,size),"Conflicting version identity")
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


def migrate_manifest_notice(content):
    # Replace only the exact standalone old notice, retaining every other
    # character, including line endings, whitespace and row order.
    lines=content.splitlines(keepends=True)
    old=[i for i,line in enumerate(lines) if line.rstrip("\r\n")==LEGACY_MANIFEST_NOTICE]
    new=[i for i,line in enumerate(lines) if line.rstrip("\r\n")==ARCHIVED_MANIFEST_NOTICE]
    if len(old)==1 and not new:
        i=old[0]
        lines[i]=ARCHIVED_MANIFEST_NOTICE+lines[i][len(LEGACY_MANIFEST_NOTICE):]
    return "".join(lines)


def plan(releases, refs, manifests, pins):
    main,public_manifest=manifests["main"],manifests["release/public"]
    records = {c:parse_manifest(manifests[c]) for c in CHANNELS}
    # A previous interrupted migration may have applied the exact standalone
    # archival notice to only one channel. No other divergence is permitted.
    require(records["main"]==records["release/public"] and
            (main==public_manifest or migrate_manifest_notice(main)==public_manifest or
             migrate_manifest_notice(public_manifest)==main),"Public/main manifests differ")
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
    orphan_tags = sorted({t for t in targets if TAG.fullmatch(t)}-set(managed)-keep,key=number)
    # Historical V1 identities cannot be pruned without stranding old installs.
    # Report V1-linked candidates separately. Apply may retire them only after
    # verifying every legacy selector and retained per-build candidate.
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


def wait_for_ref_update(ref,previous,expected):
    # gh api has no response cache unless --cache is explicitly enabled.
    # A successful PATCH may briefly be invisible on an independent GET.
    # Only the exact old head is retryable; never retry the write.
    for delay in (0,0.5,1,2,4,8):
        if delay:
            time.sleep(delay)
        observed=read_ref(ref)
        if observed==expected:
            return
        require(observed==previous,"Unexpected branch head after update: "+ref)
    raise ValueError("Branch update not visible after bounded retry: "+ref)


def read_text(ref,path):
    x=api(f"contents/{path}?ref={ref}")
    return base64.b64decode(x["content"]).decode("utf-8")


def docs_pins(ref):
    pins=set()
    files=api(f"contents/docs?ref={ref}")
    for f in files:
        if f["type"]!="file" or not f["name"].endswith((".md",".txt",".json",".svg")):
            continue
        content=read_text(ref,f["path"])
        # Historical release-note links in this one file are migrated only
        # after verified backups. Direct binary/PAK links are always pinned.
        pins.update(m.group(1).lower() for m in DOWNLOAD_LINK.finditer(content))
        if f["name"]!="DEVELOPMENT_HISTORY.md":
            pins.update(m.group(1).lower() for m in HISTORY_LINK.finditer(content))
    return pins


def live_snapshot(extra_pins):
    require(os.environ.get("GITHUB_REPOSITORY",REPO).lower()==REPO.lower(),"Wrong repository")
    refs = {c:read_ref(c) for c in CHANNELS+("dev/full-reset-lifecycle",)}
    manifests = {c:read_text(refs[c],MANIFEST) for c in CHANNELS}
    pins = set(extra_pins)
    for c in CHANNELS:
        pins.update(pins_from_text(read_text(refs[c],"README.md")))
        pins.update(docs_pins(refs[c]))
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
        wait_for_ref_update(ARCHIVE_BRANCH,head,new)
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


def verify_source_checksum(checksums,source_digest):
    declared_source=None
    for line in checksums.read_text(encoding="utf-8-sig").splitlines():
        match=re.fullmatch(r"([a-fA-F0-9]{64})[ \t]+\*?rebuilt-source\.zip",line)
        if match:
            require(declared_source is None,"Duplicate source checksum")
            declared_source=match.group(1).lower()
    require(declared_source is None or source_digest=="sha256:"+declared_source,
            "Release source checksum disagrees with source asset digest")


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
        if "SHA256SUMS.txt" in assets:
            checksums=download(tag,assets["SHA256SUMS.txt"],source)
            verify_source_checksum(checksums,assets["rebuilt-source.zip"]["digest"])
        for name in names:
            asset=assets[name]
            path=(source/name) if name=="SHA256SUMS.txt" else download(tag,asset,source)
            verified_asset(path,asset)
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


def legacy_selector_verified(code):
    start=code.find("static bool Newer(")
    end=code.find("static string ReadBuild",start)
    if start<0 or end<0:
        return False
    selector=re.sub(r"\s+","",re.sub(r"//[^\n]*","",code[start:end]))
    asset_start=code.find("internal string AssetUrl")
    asset_end=code.find("const string ManifestUrl",asset_start)
    if asset_start<0 or asset_end<0:
        return False
    asset=re.sub(r"\s+","",code[asset_start:asset_end])
    url='https://github.com/w0uFF/w0uFF-Together/releases/download/'
    if selector not in LEGACY_SELECTORS or (url+'"'+LEGACY_ASSET) not in asset:
        return False
    if "SelectForInstalled" in selector:
        identity=re.sub(r"\s+","",code)
        return ("staticReleaseIdentify(List<Release>records,stringhash){foreach(varrinrecords)if(r.DllHash==hash)returnr;returnnull;}" in identity
                and "/release/public/downloads/updates-v1.tsv" in code
                and "/release/dev/downloads/updates-v1.tsv" in code
                and "release=SelectForInstalled(records,installedRelease,build);" in identity)
    return ("/main/downloads/updates-v1.tsv" in code and
            "release=SelectUpdate(" in re.sub(r"\s+","",code))


def verify_legacy_sources(manifests,targets,archive):
    tags={r["tag"] for m in manifests.values() for r in parse_manifest(m)}
    for t in sorted(tags,key=number):
        target=targets.get(t)
        if target is None:
            # Previously retired identity: recover its exact original target
            # from already verified, permanent archive metadata.
            item=by_name(archive).get(t+"-metadata.json")
            require(item is not None,"Missing archived identity metadata: "+t)
            with tempfile.TemporaryDirectory() as d:
                p=download(ARCHIVE_TAG,item,pathlib.Path(d))
                target=json.loads(p.read_text(encoding="utf-8"))["tag_target"]
                require(api("compare/"+target["sha"]+"..."+read_ref(ARCHIVE_BRANCH))["status"] in ("ahead","identical"),"Archived legacy commit unreachable: "+t)
        require(target["type"]=="commit","Unsupported legacy source target: "+t)
        require(legacy_selector_verified(read_text(target["sha"],LEGACY_PATH)),
                "Unrecognized legacy update selector; no retirement: "+t)
    print("Verified legacy source selectors:",len(tags),flush=True)


def verify_backup(release,target,history,archive):
    tag=release["tag_name"]
    require(api("compare/"+target["sha"]+"..."+history)["status"] in ("ahead","identical"),"Archive commit unreachable")
    stored=by_name(archive)
    metadata=stored.get(tag+"-metadata.json")
    require(metadata is not None,"Missing archive metadata "+tag)
    with tempfile.TemporaryDirectory() as d:
        root=pathlib.Path(d)
        record=json.loads(download(ARCHIVE_TAG,metadata,root).read_text(encoding="utf-8"))
        require(record["tag_target"]==target and record["release"]==stable_release(release),
                "Archived metadata does not match original "+tag)
        originals=by_name(release)
        names=["rebuilt-source.zip"]
        if "SHA256SUMS.txt" in originals:
            names.append("SHA256SUMS.txt")
        names.extend(n for n in originals if n.lower().endswith(".pak"))
        expected={}
        for name in names:
            asset=originals[name]
            digest=asset["digest"]
            require(digest.startswith("sha256:") and HASH.fullmatch(digest[7:]),"Missing original digest")
            unique=tag+"-"+name if not name.lower().endswith(".pak") else digest[7:]+"-"+name
            expected[unique]=dict(name=unique,size=asset["size"],digest=digest)
        require({x["name"]:x for x in record["archive_assets"]}==expected,"Incomplete archival metadata "+tag)
        for name, asset in expected.items():
            remote=stored.get(name)
            require(remote is not None and remote["digest"]==asset["digest"] and remote["size"]==asset["size"],"Backup asset changed "+name)
            path=download(ARCHIVE_TAG,remote,root)
            verified_asset(path,asset)
            if name==tag+"-SHA256SUMS.txt":
                verify_source_checksum(path,originals["rebuilt-source.zip"]["digest"])
            if name==tag+"-rebuilt-source.zip":
                with zipfile.ZipFile(path) as z:
                    require(z.testzip() is None,"Corrupt archived ZIP")
    print("Independent archive verification:",tag,flush=True)


def require_publication_gate(refs):
    for ref, path in (("release/dev",".github/workflows/package-dev-candidate.yml"),("main",".github/workflows/sync-public-release.yml")):
        code=read_text(refs[ref],path)
        require(re.search(r"(?m)^  group: "+POLICY_GROUP+r"\s*$",code),
                "Publication workflow has not adopted shared concurrency group: "+ref)
    for status in ("queued","in_progress","waiting","pending"):
        result=api("actions/runs?status="+status+"&per_page=100")
        require(result["total_count"]<=100,"Too many active workflows to prove safety")
        for run in result["workflow_runs"]:
            if run.get("name") in ("Package verified Wouff Dev candidate","Synchronize Public release metadata"):
                raise ValueError("Publication queued/running; defer retirement")


def take_lock(main):
    # Cooperative inter-process ref lock: publishers outside GitHub Actions
    # must acquire exactly this lock as well before touching live release refs.
    api("git/refs",{"ref":"refs/heads/"+LOCK_BRANCH,"sha":main},"POST")
    require(read_ref(LOCK_BRANCH)==main,"Maintenance lock was not acquired")


def release_lock(main):
    require(read_ref(LOCK_BRANCH)==main,"Maintenance lock ownership changed")
    gh("api","--method","DELETE",f"repos/{REPO}/git/refs/heads/{LOCK_BRANCH}")


def commit_text_changes(ref,expected,changes):
    if not changes:
        return expected
    require(read_ref(ref)==expected,"Concurrent branch update: "+ref)
    tree=api("git/commits/"+expected)["tree"]["sha"]
    tree=api("git/trees",{"base_tree":tree,"tree":[dict(path=p,mode="100644",type="blob",content=s) for p,s in changes.items()]},"POST")["sha"]
    commit=api("git/commits",{"message":"Preserve release history links and legacy updater identities","tree":tree,"parents":[expected]},"POST")["sha"]
    require(read_ref(ref)==expected,"Concurrent branch update before write")
    api("git/refs/heads/"+ref,{"sha":commit,"force":False},"PATCH")
    wait_for_ref_update(ref,expected,commit)
    return commit


def rewrite_history(content,retired):
    def replacement(match):
        tag=match.group(1).lower()
        return ARCHIVE_URL+tag+"-metadata.json" if tag in retired else match.group(0)
    return HISTORY_LINK.sub(replacement,content)


def migrate_links_and_comments(refs,retired):
    updated=dict(refs)
    for ref in CHANNELS:
        sha=updated[ref]
        changes={}
        history="docs/DEVELOPMENT_HISTORY.md"
        text=read_text(sha,history)
        migrated=rewrite_history(text,retired)
        if migrated!=text:
            changes[history]=migrated
        readme=read_text(sha,"README.md")
        marker="[Historical corresponding source and release metadata](https://github.com/w0uFF/w0uFF-Together/releases/tag/"+ARCHIVE_TAG+")."
        if marker not in readme:
            anchor="Corresponding source accompanies public native releases."
            require(anchor in readme,"README source notice changed; review required")
            changes["README.md"]=readme.replace(anchor,anchor+" "+marker,1)
        manifest=read_text(sha,MANIFEST)
        migrated=migrate_manifest_notice(manifest)
        if migrated!=manifest:
            changes[MANIFEST]=migrated
            require(parse_manifest(migrated)==parse_manifest(manifest),"Identity migration changed data")
        updated[ref]=commit_text_changes(ref,sha,changes)
    return updated


def require_enable_marker(main):
    require(read_text(main,ENABLE_PATH)==ENABLE_MARKER,"Retention not enabled by current main marker")


def apply_retention(extra_pins,expected_main=None):
    refs,manifests,releases,tagrefs,pins=live_snapshot(extra_pins)
    require(expected_main is None or refs["main"]==expected_main,"Main changed after retention plan")
    require_enable_marker(refs["main"])
    result=plan(releases,tagrefs,manifests,pins)
    require_publication_gate(refs)
    if not result["archive_candidates"] and not result["orphan_managed_tags"]:
        print("Retention already satisfied")
        return
    require(not result["archive_blocked"],"A candidate lacks verified source/commit; no deletion")
    # Orphan tags are separately reviewed below. No metadata = preserve.
    lock=refs["main"]
    take_lock(lock)
    try:
        require(refs=={c:read_ref(c) for c in refs},"Live branches changed before backup")
        require_enable_marker(refs["main"])
        targets={x["ref"].removeprefix("refs/tags/"):x["object"] for x in tagrefs}
        by_tag={r["tag_name"]:r for r in releases}
        retired=set(result["archive_candidates"])
        history=archive_history([targets[t] for t in result["archive_candidates"]],refs["main"])
        archive=archive_release(history)
        # Verify safety from every actual shipped V1 selector before deleting.
        verify_legacy_sources(manifests,targets,archive)
        for tag in result["archive_candidates"]:
            require(refs=={c:read_ref(c) for c in refs},"Live heads changed while archiving")
            require(stable_release(api("releases/tags/"+tag))==stable_release(by_tag[tag]),"Original release changed")
            require(api("git/ref/tags/"+tag)["object"]==targets[tag],"Tag target changed")
            if tag+"-metadata.json" in by_name(archive):
                # Existing complete metadata is only a resume hint. The
                # independent pass below still downloads and checks every
                # byte, original release identity and archive reachability.
                print("Resuming archived candidate:",tag,flush=True)
            else:
                archive_one(by_tag[tag],targets[tag],archive,history)
        archive=archive_release(history)
        for tag in result["archive_candidates"]:
            verify_backup(by_tag[tag],targets[tag],history,archive)
        # Resume idempotently if the release delete succeeded but tag deletion failed.
        orphan_ready=[]
        for tag in result["orphan_managed_tags"]:
            metadata=by_name(archive).get(tag+"-metadata.json")
            if metadata is None:
                print("Preserving orphan without proven archive:",tag,flush=True)
                continue
            with tempfile.TemporaryDirectory() as d:
                stored=json.loads(download(ARCHIVE_TAG,metadata,pathlib.Path(d)).read_text(encoding="utf-8"))
                original=stored["release"]
                require(original["tag_name"]==tag and stored["tag_target"]==targets[tag],"Orphan archive identity mismatch")
                verify_backup(original,targets[tag],history,archive)
            orphan_ready.append(tag)
        # Preserve historical links without keeping old installer packages.
        refs=migrate_links_and_comments(refs,retired)
        latest_refs,latest_manifests,latest_releases,latest_tags,latest_pins=live_snapshot(extra_pins)
        require(latest_manifests["main"]==latest_manifests["release/public"],"Public/main manifests differ after migration")
        latest_plan=plan(latest_releases,latest_tags,latest_manifests,latest_pins)
        require(latest_refs==refs and set(latest_plan["archive_candidates"])==retired,
                "Live plan changed during backup; no deletion")
        require(all(parse_manifest(latest_manifests[k])==parse_manifest(manifests[k]) for k in CHANNELS),"Historical identity changed")
        require_publication_gate(refs)
        require_enable_marker(refs["main"])
        for tag in result["archive_candidates"]:
            require(refs=={c:read_ref(c) for c in refs},"Live heads changed before delete")
            require(read_ref(LOCK_BRANCH)==lock,"Maintenance lock lost")
            original=by_tag[tag]
            require(stable_release(api("releases/tags/"+tag))==stable_release(original),"Original release changed before deletion")
            require(api("git/ref/tags/"+tag)["object"]==targets[tag],"Tag moved before deletion")
            # No --cleanup-tag shortcut: delete exact release ID, verify then
            # remove only the exact managed tag whose target was preserved.
            require(TAG.fullmatch(tag) and tag not in latest_plan["retain"],"Protected release")
            gh("api","--method","DELETE",f"repos/{REPO}/releases/{original['id']}")
            missing=gh("api",f"repos/{REPO}/releases/tags/{tag}",check=False)
            require("HTTP 404" in missing.stderr,"Release deletion not verified")
            require(api("git/ref/tags/"+tag)["object"]==targets[tag],"Tag changed after release deletion")
            gh("api","--method","DELETE",f"repos/{REPO}/git/refs/tags/{tag}")
            missing=gh("api",f"repos/{REPO}/git/ref/tags/{tag}",check=False)
            require("HTTP 404" in missing.stderr,"Tag deletion not verified")
            print("Retired",tag,flush=True)
        for tag in orphan_ready:
            require(refs=={c:read_ref(c) for c in refs} and read_ref(LOCK_BRANCH)==lock,"Live refs changed")
            require(tag not in latest_plan["retain"] and TAG.fullmatch(tag),"Protected orphan")
            missing=gh("api",f"repos/{REPO}/releases/tags/{tag}",check=False)
            require("HTTP 404" in missing.stderr,"Orphan has a live release")
            require(api("git/ref/tags/"+tag)["object"]==targets[tag],"Orphan tag moved")
            gh("api","--method","DELETE",f"repos/{REPO}/git/refs/tags/{tag}")
            missing=gh("api",f"repos/{REPO}/git/ref/tags/{tag}",check=False)
            require("HTTP 404" in missing.stderr,"Orphan tag deletion not verified")
        final_refs,final_manifests,final_releases,final_tags,final_pins=live_snapshot(extra_pins)
        require(final_manifests["main"]==final_manifests["release/public"],"Public/main manifests differ after retirement")
        final=plan(final_releases,final_tags,final_manifests,final_pins)
        require(final_refs==refs and not final["archive_candidates"],"Retention changed during apply")
        final["deletion_performed"]=bool(retired or orphan_ready)
        print(json.dumps(final,indent=2))
    finally:
        release_lock(lock)


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--pin",action="append",default=[],help="Explicit additional managed release pin")
    parser.add_argument("--archive-tag",action="append",default=[],help="Prepare a specific candidate archive; never delete")
    parser.add_argument("--apply-retention",action="store_true",help="Archive, independently verify and retire eligible managed releases under the publication gate")
    parser.add_argument("--expected-main",help="Exact main commit checked out during workflow plan")
    args=parser.parse_args()
    require(not (args.apply_retention and args.archive_tag),"Choose one maintenance mode")
    require(all(TAG.fullmatch(t) for t in args.pin+args.archive_tag),"Invalid managed release tag")
    if args.apply_retention:
        apply_retention(args.pin,args.expected_main)
        return
    refs,manifests,releases,tagrefs,pins=live_snapshot(args.pin)
    result=plan(releases,tagrefs,manifests,pins)
    print(json.dumps(result,indent=2))
    if args.archive_tag:
        require(set(args.archive_tag)<=set(result["archive_candidates"])-set(result["archive_blocked"]),"Requested archive is not eligible")
        require_publication_gate(refs)
        lock=refs["main"]
        take_lock(lock)
        try:
            targets={x["ref"].removeprefix("refs/tags/"):x["object"] for x in tagrefs}
            history=archive_history([targets[t] for t in args.archive_tag],refs["main"])
            archive=archive_release(history)
            by_tag={r["tag_name"]:r for r in releases}
            for tag in args.archive_tag:
                require(refs=={c:read_ref(c) for c in refs},"Live branches changed; stop")
                require(stable_release(api("releases/tags/"+tag))==stable_release(by_tag[tag]),"Release changed; rerun plan")
                archive_one(by_tag[tag],targets[tag],archive,history)
                verify_backup(by_tag[tag],targets[tag],history,archive_release(history))
        finally:
            release_lock(lock)

if __name__=="__main__":
    main()
