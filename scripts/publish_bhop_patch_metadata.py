"""One-shot, owner-approved Public B-Hop patch metadata hotfix based on exact beta.4.
Run only after native Windows, portable JSON and installer CI succeed;
never promote the separate Dev Race candidate or rebuild the release.
"""
import base64, hashlib, io, json, os, pathlib, shutil, struct, subprocess, sys, tempfile, zipfile
ROOT=pathlib.Path.cwd();REPO='w0uFF/w0uFF-Together';BUILD='DEV-37-7';VERSION='0.9.3-beta.5';TAG='dev-37-7';BASE='927bb59dddd2aea9d2566b8ce85d5a1c5323df86';OLD_TAG='dev-37-6'
OLD_DLL='baad8bc503a019107681f03aff815b618e951b973a2f5cc2e485f5830772e016';OLD_EXE='4cc6574c2664f2ed356144b327b071f078f9535227b72aa1da2aa4c1f2362424'
PAKS={'ChainedTogether-BHop-Strict-Revert-GPT-v03_P.pak':'519db5c0eae456cf19394952fdce19d7b55a28163bcb8dfa8c9073a283428cd8','ChainedTogether-Race-1to4-GPT_P.pak':'db6d7a2294ecd401c8eae050cb82ef7773ff2db93d7b014a6397e93aa2776aee','JnkProd-BHop_P.pak':'159ab82369962dbcb379bc5e7e2d83b407d473d1efbf32102ecc9bd4bc04767a'}
def run(*args,cwd=ROOT):return subprocess.check_output(args,cwd=cwd,text=True).strip()
def api(path,*args):return json.loads(run('gh','api',f'repos/{REPO}/{path}',*args))
def sha(data):return hashlib.sha256(data).hexdigest()
def manifest(branch):return base64.b64decode(api('contents/downloads/updates-v1.tsv','-X','GET','-f','ref='+branch)['content'])
def last(m):return [x for x in m.decode().splitlines() if x.startswith('DEV-')][-1]
def decode_setup(data):
 assert data[:2]==b'MZ' and data[-8:]==b'WOUFFV4!';n=struct.unpack_from('<Q',data,len(data)-16)[0];payload=data[-48-n:-48];assert len(payload)==n and hashlib.sha256(payload).digest()==data[-48:-16];return data[:-48-n],payload
source=run('git','rev-parse','HEAD');assert source=='2f47beb8aa86b0511eccde382f2cda62debaebab' and os.environ['GITHUB_REF_NAME']=='dev/publish-beta33-bhop-metadata'
ci=api('actions/runs/52601599388')
assert ci['head_sha']==source and ci['status']=='completed' and ci['conclusion']=='success'
jobs=api('actions/runs/52601599388/jobs')['jobs']
for name in ['portable','windows']:assert any(j['name']==name and j['conclusion']=='success' for j in jobs)
artifact=api('actions/artifacts/18180750088')
assert artifact['workflow_run']['head_sha']==source and not artifact['expired'] and artifact['digest']=='sha256:7363992db97f6effc8040785d3732860152b783a5697f936eb5c152afc961023'
archive=subprocess.check_output(['gh','api',f'repos/{REPO}/actions/artifacts/18180750088/zip'])
assert sha(archive)==artifact['digest'].split(':')[1]
destination=ROOT/'verified-ci';destination.mkdir()
with zipfile.ZipFile(io.BytesIO(archive)) as z:
 assert z.testzip() is None and set(z.namelist())=={'d3d12.dll','rebuilt-source.zip'}
 for name in z.namelist():(destination/name).write_bytes(z.read(name))
print('EXACT CI ARTIFACT VERIFIED',artifact['digest'])
assert run('git','rev-parse','HEAD^')==BASE,'Not exact approved public baseline'
assert BUILD.encode() in (ROOT/'next/overlay/src/gui/gui.cpp').read_bytes()
assert VERSION.encode() in (ROOT/'next/overlay/src/gui/gui.cpp').read_bytes()
public=manifest('release/public');main=manifest('main');dev=manifest('release/dev');assert main==public
assert last(public).startswith('DEV-37-6\t27499314\t'+OLD_DLL+'\t'+OLD_EXE+'\t')
assert last(dev).startswith('DEV-37-5\t27499314\t'),'Separate Race candidate changed; abort'
assert BUILD.encode() not in public and BUILD.encode() not in dev
heads={b:api('git/ref/heads/'+b)['object']['sha'] for b in ['main','release/public','release/dev']}
old=api('releases/tags/'+OLD_TAG);assert api('git/ref/tags/'+OLD_TAG)['object']['sha']==BASE
with tempfile.TemporaryDirectory() as tmp:
 tmp=pathlib.Path(tmp); prior=tmp/'prior';prior.mkdir();assets=tmp/'release';assets.mkdir();kit=tmp/'kit';kit.mkdir()
 run('gh','release','download',OLD_TAG,'--repo',REPO,'--dir',str(prior))
 old_exe=f'WouffTogether-Setup-0.9.3-beta.4.exe';assert sha((prior/old_exe).read_bytes())==OLD_EXE
 for name,digest in {**PAKS,old_exe:OLD_EXE,'d3d12.dll':OLD_DLL}.items():
  a=next(x for x in old['assets'] if x['name']==name);assert a['digest']=='sha256:'+digest and sha((prior/name).read_bytes())==digest
 stub,payload=decode_setup((prior/old_exe).read_bytes());(tmp/'stub.exe').write_bytes(stub)
 expected={'Install-Wouff-Together.ps1','Start-Wouff-Profile.ps1','Apply-Wouff-Profile.ps1','Start-Wouff-Profile.bat','SteamProfileLauncher.cs','d3d12.dll','DLLSHA256.txt'}|{'PakProfiles/'+n for n in PAKS}
 with zipfile.ZipFile(io.BytesIO(payload)) as z:
  assert z.testzip() is None and set(z.namelist())==expected
  for n in expected:
   p=kit/n;p.parent.mkdir(parents=True,exist_ok=True);p.write_bytes(z.read(n))
 for n in PAKS:assert sha((kit/'PakProfiles'/n).read_bytes())==PAKS[n]
 for n in ['Start-Wouff-Profile.ps1','Apply-Wouff-Profile.ps1','Start-Wouff-Profile.bat','SteamProfileLauncher.cs']:
  assert (kit/n).read_bytes().replace(b'\r\n',b'\n')==(ROOT/'next/overlay/profile/v4'/n).read_bytes().replace(b'\r\n',b'\n')
 dll=ROOT/'verified-ci/d3d12.dll';binary=dll.read_bytes();assert binary[:2]==b'MZ' and BUILD.encode() in binary and VERSION.encode() in binary
 offset=struct.unpack_from('<I',binary,0x3c)[0];assert binary[offset:offset+4]==b'PE\x00\x00' and struct.unpack_from('<H',binary,offset+4)[0]==0x8664
 dll_hash=sha(binary);assert dll_hash!=OLD_DLL
 rebuilt=ROOT/'verified-ci/rebuilt-source.zip'
 with zipfile.ZipFile(rebuilt) as z:
  assert z.testzip() is None
  for n in ('src/features/settings_profiles_store.hpp','src/gui/gui.cpp','tests/settings_profiles_json_test.cpp'):
   assert z.read('w0uFF-Together/'+n).replace(b'\r\n',b'\n')==(ROOT/'next/overlay'/n).read_bytes().replace(b'\r\n',b'\n')
 shutil.copyfile(dll,kit/'d3d12.dll');(kit/'DLLSHA256.txt').write_text(dll_hash+'\n')
 (tmp/'public.tsv').write_bytes(public);(tmp/'dev.tsv').write_bytes(dev)
 run(sys.executable,'next/overlay/installer/v4/refresh_wouff_backup_hashes.py','--installer',str(kit/'Install-Wouff-Together.ps1'),'--public',str(tmp/'public.tsv'),'--dev',str(tmp/'dev.tsv'),'--expected-build',BUILD)
 setup=assets/f'WouffTogether-Setup-{VERSION}.exe';run(sys.executable,'next/overlay/installer/v4/build_wouff_setup.py','--stub',str(tmp/'stub.exe'),'--kit',str(kit),'--out',str(setup));shutil.copyfile(setup,assets/f'WouffTogether-Setup-{BUILD}.exe')
 stub2,payload2=decode_setup(setup.read_bytes());assert stub2==stub
 with zipfile.ZipFile(io.BytesIO(payload2)) as z:
  assert z.testzip() is None and set(z.namelist())==expected
  for n in expected:assert z.read(n)==(kit/n).read_bytes()
 for n in PAKS:shutil.copyfile(prior/n,assets/n)
 shutil.copyfile(dll,assets/dll.name);shutil.copyfile(rebuilt,assets/rebuilt.name)
 checks={p.name:sha(p.read_bytes()) for p in assets.iterdir()};(assets/'SHA256SUMS.txt').write_text(''.join(f'{checks[n]}  {n}\n' for n in sorted(checks)))
 notes='''## B-Hop patch metadata

- Profiles/startup.json now includes bhop_patch: vanilla, gpt, claude or unknown, detected when the mod starts.
- External tools can stage a patch using the installed Start-Wouff-Profile.ps1 with -StageOnly and -Selection, without displaying the launcher or starting the game. Editing JSON alone does not switch a PAK.
- Based on Public 0.9.3-beta.4. The separate Race regression candidate stays Dev-only.
- Portable JSON and Windows x64 CI verified. Installer support is unchanged from the previously validated release. Supported Steam build: **27499314**. Live game test remains pending.
'''
 (tmp/'notes.md').write_text(notes);setup_hash=sha(setup.read_bytes());row=f'# WOUFF_PUBLIC_VERSION\t{BUILD}\t{VERSION}\n# WOUFF_UPDATE_SUMMARY\t{BUILD}\tDetected B-Hop PAK in Profiles/startup.json: vanilla, gpt, claude, unknown. | Documented external-tool staging without the launcher.\n{BUILD}\t27499314\t{dll_hash}\t{setup_hash}\t{setup.stat().st_size}\n'.encode()
 # Stage the exact immutable package as a prerelease, never rebuild for Public.
 run('gh','release','create',TAG,'--repo',REPO,'--target',source,'--prerelease','--latest=false','--title',f'Wouff Together {VERSION} (B-Hop patch metadata)','--notes-file',str(tmp/'notes.md'),*(str(p) for p in sorted(assets.iterdir())))
 actual=api('releases/tags/'+TAG);assert actual['prerelease'] and not actual['draft'] and api('git/ref/tags/'+TAG)['object']['sha']==source
 assert {a['name'] for a in actual['assets']}=={p.name for p in assets.iterdir()}
 for a in actual['assets']:assert a['digest']=='sha256:'+sha((assets/a['name']).read_bytes()) and a['size']==(assets/a['name']).stat().st_size
 verify=tmp/'verify';verify.mkdir();run('gh','release','download',TAG,'--repo',REPO,'--dir',str(verify));assert all((verify/p.name).read_bytes()==p.read_bytes() for p in assets.iterdir())
 # Owner explicitly requested direct Public promotion for this change. Do not
 # touch Dev updates: they include an unapproved Race-specific development.
 assert all(api('git/ref/heads/'+b)['object']['sha']==heads[b] for b in heads)
 assert manifest('main')==main and manifest('release/public')==public and manifest('release/dev')==dev
 run('git','config','user.name','github-actions[bot]');run('git','config','user.email','41898282+github-actions[bot]@users.noreply.github.com')
 run('git','fetch','--depth=1','origin',*[f'+refs/heads/{b}:refs/remotes/origin/{b}' for b in ['main','release/public']])
 refs=[]
 for b in ['main','release/public']:
  assert run('git','rev-parse','origin/'+b)==heads[b]
  w=tmp/('work-'+b.replace('/','-'));run('git','worktree','add','--detach',str(w),heads[b]);m=w/'downloads/updates-v1.tsv';assert m.read_bytes()==public;m.write_bytes(public+row)
  r=w/'README.md';s=r.read_text().replace('0.9.3-beta.4',VERSION).replace(OLD_TAG,TAG);s=s.replace('preset filename.','preset filename, and detected B-Hop patch.');r.write_text(s)
  h=w/'docs/DEVELOPMENT_HISTORY.md';h.write_text(h.read_text().rstrip()+f'\n\n- {VERSION} ({BUILD}): exact Public B-Hop patch metadata hotfix. Source `{source}`; DLL SHA-256 `{dll_hash}`; installer SHA-256 `{setup_hash}`. Separate Dev Race candidate unchanged.\n')
  n=w/'docs/release-notes'/f'{TAG}.md';n.parent.mkdir(parents=True,exist_ok=True);n.write_text(notes)
  shutil.copyfile(ROOT/'docs/ACTIVE_PROFILE_METADATA.md',w/'docs/ACTIVE_PROFILE_METADATA.md')
  run('git','add','README.md','downloads/updates-v1.tsv','docs/DEVELOPMENT_HISTORY.md','docs/ACTIVE_PROFILE_METADATA.md',str(n.relative_to(w)),cwd=w);run('git','commit','-m',f'Promote exact {VERSION} B-Hop patch metadata hotfix ({b})',cwd=w);refs.append(f'{run("git","rev-parse","HEAD",cwd=w)}:refs/heads/{b}')
 assert all(api('git/ref/heads/'+b)['object']['sha']==heads[b] for b in heads)
 run('git','push','--atomic','origin',*refs)
 assert manifest('main')==public+row and manifest('release/public')==public+row and manifest('release/dev')==dev
 print(f'PUBLIC VERIFIED {BUILD} {VERSION} source={source} dll_sha256={dll_hash} installer_sha256={setup_hash} URL={actual["html_url"]}')
