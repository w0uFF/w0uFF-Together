"""One-shot, owner-approved Dev performance and Settings packaging.
Run only after native Windows, portable JSON and installer CI succeed;
never promote the separate Dev Race candidate or rebuild the release.
"""
import base64, hashlib, io, json, os, pathlib, shutil, struct, subprocess, sys, tempfile, zipfile
ROOT=pathlib.Path.cwd();REPO='w0uFF/w0uFF-Together';BUILD='DEV-38-1';VERSION='0.9.4-beta.1';TAG='dev-38-1';BASE='bd75b4dc2e90aa1b1a40a9e00b87cd59f3cbddcb';OLD_TAG='dev-37-11'
OLD_DLL='747a4a935f68a60f538bb4380a38a815ef3c3a8a3066c2c384bb4cd0852ed6de';OLD_EXE='7c044411898f40b3bb24cff77e1de7637558900ba7f788505d5f17e7f96a12ac'
PAKS={'ChainedTogether-BHop-Strict-Revert-GPT-v03_P.pak':'519db5c0eae456cf19394952fdce19d7b55a28163bcb8dfa8c9073a283428cd8','ChainedTogether-Race-1to4-GPT_P.pak':'db6d7a2294ecd401c8eae050cb82ef7773ff2db93d7b014a6397e93aa2776aee','JnkProd-BHop_P.pak':'159ab82369962dbcb379bc5e7e2d83b407d473d1efbf32102ecc9bd4bc04767a'}
def run(*args,cwd=ROOT):return subprocess.check_output(args,cwd=cwd,text=True).strip()
def api(path,*args):return json.loads(run('gh','api',f'repos/{REPO}/{path}',*args))
def sha(data):return hashlib.sha256(data).hexdigest()
def manifest(branch):return base64.b64decode(api('contents/downloads/updates-v1.tsv','-X','GET','-f','ref='+branch)['content'])
def last(m):return [x for x in m.decode().splitlines() if x.startswith('DEV-')][-1]
def decode_setup(data):
 assert data[:2]==b'MZ' and data[-8:]==b'WOUFFV4!';n=struct.unpack_from('<Q',data,len(data)-16)[0];payload=data[-48-n:-48];assert len(payload)==n and hashlib.sha256(payload).digest()==data[-48:-16];return data[:-48-n],payload
source=run('git','rev-parse','HEAD');assert source=='0677dcae713671ff3141317741ba5ac3a70584c3' and os.environ['GITHUB_REF_NAME']=='dev/publish-beta38-perf-audit'
ci=api('actions/runs/52637535751');assert ci['head_sha']==source and ci['status']=='completed' and ci['conclusion']=='success'
jobs=api('actions/runs/52637535751/jobs')['jobs']
for name in ['portable','windows','profile_installer']:assert any(j['name']==name and j['conclusion']=='success' for j in jobs)
artifacts=api('actions/runs/52637535751/artifacts')['artifacts']
for artifact_name,dest,expected_files in [('current-sdk-windows-candidate','verified-ci',{'d3d12.dll','rebuilt-source.zip'}),('wouff-installer-stub-v4','verified-stub',{'WouffSetupStub.exe'})]:
 a=next(a for a in artifacts if a['name']==artifact_name and not a['expired']);assert a['workflow_run']['head_sha']==source
 data=subprocess.check_output(['gh','api',f'repos/{REPO}/actions/artifacts/{a["id"]}/zip']);assert a['digest']=='sha256:'+sha(data)
 target=ROOT/dest;target.mkdir()
 with zipfile.ZipFile(io.BytesIO(data)) as z:
  assert z.testzip() is None and set(z.namelist())==expected_files
  for n in z.namelist():(target/n).write_bytes(z.read(n))
 print('EXACT CI ARTIFACT VERIFIED',artifact_name,a['digest'])
assert run('git','merge-base',BASE,source)==BASE,'Not exact Dev continuation'
assert BUILD.encode() in (ROOT/'next/overlay/src/gui/gui.cpp').read_bytes()
assert VERSION.encode() in (ROOT/'next/overlay/src/gui/gui.cpp').read_bytes()
public=manifest('release/public');main=manifest('main');dev=manifest('release/dev');assert main==public
assert last(public).startswith('DEV-37-11\t27499314\t'+OLD_DLL+'\t'+OLD_EXE+'\t'),'Public candidate changed; abort'
assert last(dev).startswith('DEV-37-11\t27499314\t'+OLD_DLL+'\t'+OLD_EXE+'\t'),'Dev candidate changed; abort'
assert BUILD.encode() not in public and BUILD.encode() not in dev
heads={b:api('git/ref/heads/'+b)['object']['sha'] for b in ['main','release/public','release/dev']}
old=api('releases/tags/'+OLD_TAG);assert api('git/ref/tags/'+OLD_TAG)['object']['sha']==BASE
with tempfile.TemporaryDirectory() as tmp:
 tmp=pathlib.Path(tmp); prior=tmp/'prior';prior.mkdir();assets=tmp/'release';assets.mkdir();kit=tmp/'kit';kit.mkdir()
 run('gh','release','download',OLD_TAG,'--repo',REPO,'--dir',str(prior))
 old_exe=f'WouffTogether-Setup-0.9.3-beta.9.exe';assert sha((prior/old_exe).read_bytes())==OLD_EXE
 for name,digest in {**{k:v for k,v in PAKS.items() if k!='ChainedTogether-Race-1to4-GPT_P.pak'},old_exe:OLD_EXE,'d3d12.dll':OLD_DLL}.items():
  a=next(x for x in old['assets'] if x['name']==name);assert a['digest']=='sha256:'+digest and sha((prior/name).read_bytes())==digest
 _,payload=decode_setup((prior/old_exe).read_bytes());stub=(ROOT/'verified-stub/WouffSetupStub.exe').read_bytes();assert stub[:2]==b'MZ';(tmp/'stub.exe').write_bytes(stub)
 expected={'Install-Wouff-Together.ps1','Start-Wouff-Profile.ps1','Apply-Wouff-Profile.ps1','Start-Wouff-Profile.bat','SteamProfileLauncher.cs','d3d12.dll','DLLSHA256.txt'}|{'PakProfiles/'+n for n in PAKS}
 with zipfile.ZipFile(io.BytesIO(payload)) as z:
  assert z.testzip() is None and set(z.namelist())==expected
  for n in expected:
   p=kit/n;p.parent.mkdir(parents=True,exist_ok=True);p.write_bytes(z.read(n))
 for n in PAKS:assert sha((kit/'PakProfiles'/n).read_bytes())==PAKS[n]
 for n in ['Start-Wouff-Profile.ps1','Apply-Wouff-Profile.ps1','Start-Wouff-Profile.bat','SteamProfileLauncher.cs']:
  shutil.copyfile(ROOT/'next/overlay/profile/v4'/n,kit/n)
 shutil.copyfile(ROOT/'next/overlay/installer/v4/Install-Wouff-Together.ps1',kit/'Install-Wouff-Together.ps1')
 dll=ROOT/'verified-ci/d3d12.dll';binary=dll.read_bytes();assert binary[:2]==b'MZ' and BUILD.encode() in binary and VERSION.encode() in binary
 offset=struct.unpack_from('<I',binary,0x3c)[0];assert binary[offset:offset+4]==b'PE\x00\x00' and struct.unpack_from('<H',binary,offset+4)[0]==0x8664
 dll_hash=sha(binary);assert dll_hash!=OLD_DLL
 rebuilt=ROOT/'verified-ci/rebuilt-source.zip'
 with zipfile.ZipFile(rebuilt) as z:
  assert z.testzip() is None
  for n in ('src/features/settings_profiles_store.hpp','src/features/global_preferences_json.hpp','src/gui/gui.cpp','tests/settings_profiles_json_test.cpp','src/features/ghost_session.hpp','src/gui/native_full_reset.cpp','tests/ghost_session_test.cpp','src/features/performance_audit.hpp','src/features/frame_metrics.hpp','src/features/hud_snapshot_mailbox.hpp','src/features/practice_splits.hpp','tests/performance_audit_test.cpp','tests/mailbox_audit_test.cpp'):
   assert z.read('w0uFF-Together/'+n).replace(b'\r\n',b'\n')==(ROOT/'next/overlay'/n).read_bytes().replace(b'\r\n',b'\n')
 shutil.copyfile(dll,kit/'d3d12.dll');(kit/'DLLSHA256.txt').write_text(dll_hash+'\n')
 (tmp/'public.tsv').write_bytes(public);(tmp/'dev.tsv').write_bytes(dev)
 # Owner-approved major rollover: retain strict numeric manifest validation and
 # require precisely the next major, minor one; never reuse an identifier.
 import importlib.util
 spec=importlib.util.spec_from_file_location('backup_hashes',ROOT/'next/overlay/installer/v4/refresh_wouff_backup_hashes.py');helper=importlib.util.module_from_spec(spec);spec.loader.exec_module(helper)
 versions=set(helper.parse_manifest(public))|set(helper.parse_manifest(dev))
 major,minor=max(tuple(map(int,v.split('-')[1:])) for v in versions)
 assert (major,minor)==(37,11) and BUILD==f'DEV-{major+1}-1' and BUILD not in versions
 install=kit/'Install-Wouff-Together.ps1';install.write_bytes(helper.refresh(install.read_bytes(),public,dev))
 setup=assets/f'WouffTogether-Setup-{VERSION}.exe';run(sys.executable,'next/overlay/installer/v4/build_wouff_setup.py','--stub',str(tmp/'stub.exe'),'--kit',str(kit),'--out',str(setup));shutil.copyfile(setup,assets/f'WouffTogether-Setup-{BUILD}.exe')
 stub2,payload2=decode_setup(setup.read_bytes());assert stub2==stub
 with zipfile.ZipFile(io.BytesIO(payload2)) as z:
  assert z.testzip() is None and set(z.namelist())==expected
  for n in expected:assert z.read(n)==(kit/n).read_bytes()
 for n in PAKS:shutil.copyfile(kit/'PakProfiles'/n,assets/n)
 shutil.copyfile(dll,assets/dll.name);shutil.copyfile(rebuilt,assets/rebuilt.name)
 checks={p.name:sha(p.read_bytes()) for p in assets.iterdir()};(assets/'SHA256SUMS.txt').write_text(''.join(f'{checks[n]}  {n}\n' for n in sorted(checks)))
 notes='''## Dev performance audit update

- Reduced redundant native Ghost visual work, disabled input sample publication, duplicate map-floor queries, split plan copies and unchanged settings JSON serialization.
- Opt-in 10-second subsystem CPU and frame pacing audit, with 2-second warmup. B-Hop profile selector moved to Settings. No change to RTA/IGT clocks, record sample interval, OBS routes or archive format.
- Race modifications remain Dev only. Public stays at 0.9.3-beta.9.
- Windows build, portable tests and installer fixtures verified. Live FPS, timer, ghost and OBS validation pending. Supported Steam build: **27499314**.
'''
 (tmp/'notes.md').write_text(notes);setup_hash=sha(setup.read_bytes());row=f'# WOUFF_PUBLIC_VERSION\t{BUILD}\t{VERSION}\n# WOUFF_UPDATE_SUMMARY\t{BUILD}\tRuntime performance audit. | Reduced redundant idle work and copies; same timing and feature precision.\n{BUILD}\t27499314\t{dll_hash}\t{setup_hash}\t{setup.stat().st_size}\n'.encode()
 # Stage the exact immutable package as a prerelease, never rebuild for Public.
 run('gh','release','create',TAG,'--repo',REPO,'--target',source,'--prerelease','--latest=false','--title',f'Wouff Together {VERSION} (Dev performance audit)','--notes-file',str(tmp/'notes.md'),*(str(p) for p in sorted(assets.iterdir())))
 actual=api('releases/tags/'+TAG);assert actual['prerelease'] and not actual['draft'] and api('git/ref/tags/'+TAG)['object']['sha']==source
 assert {a['name'] for a in actual['assets']}=={p.name for p in assets.iterdir()}
 for a in actual['assets']:assert a['digest']=='sha256:'+sha((assets/a['name']).read_bytes()) and a['size']==(assets/a['name']).stat().st_size
 verify=tmp/'verify';verify.mkdir();run('gh','release','download',TAG,'--repo',REPO,'--dir',str(verify));assert all((verify/p.name).read_bytes()==p.read_bytes() for p in assets.iterdir())
 # Dev only. Do not change main or release/public.
 assert all(api('git/ref/heads/'+b)['object']['sha']==heads[b] for b in heads)
 assert manifest('main')==main and manifest('release/public')==public and manifest('release/dev')==dev
 run('git','config','user.name','github-actions[bot]');run('git','config','user.email','41898282+github-actions[bot]@users.noreply.github.com')
 b='release/dev'
 run('git','fetch','--depth=1','origin',f'+refs/heads/{b}:refs/remotes/origin/{b}')
 assert run('git','rev-parse','origin/'+b)==heads[b]
 w=tmp/'work-dev';run('git','worktree','add','--detach',str(w),heads[b]);m=w/'downloads/updates-v1.tsv';assert m.read_bytes()==dev;m.write_bytes(dev+row)
 r=w/'README.md';s=r.read_text().replace('0.9.3-beta.8',VERSION).replace('0.9.3-beta.9',VERSION).replace('dev-37-10',TAG).replace(OLD_TAG,TAG)
 s=s.replace('**Public beta:', '**Dev beta:').replace('Public users should remove','Public users (still on 0.9.3-beta.9) should remove')
 r.write_text(s)
 h=w/'docs/DEVELOPMENT_HISTORY.md';h.write_text(h.read_text().rstrip()+f'\n\n- {VERSION} ({BUILD}): Dev performance audit, source `{source}`; DLL SHA-256 `{dll_hash}`; installer SHA-256 `{setup_hash}`. Live verification pending; Public unchanged.\n')
 n=w/'docs/release-notes'/f'{TAG}.md';n.parent.mkdir(parents=True,exist_ok=True);n.write_text(notes)
 shutil.copyfile(ROOT/'docs/PERFORMANCE_AUDIT.md',w/'docs/PERFORMANCE_AUDIT.md')
 run('git','add','README.md','downloads/updates-v1.tsv','docs/DEVELOPMENT_HISTORY.md','docs/PERFORMANCE_AUDIT.md',str(n.relative_to(w)),cwd=w)
 run('git','commit','-m',f'Publish exact {VERSION} Dev performance candidate',cwd=w)
 commit=run('git','rev-parse','HEAD',cwd=w)
 assert all(api('git/ref/heads/'+b)['object']['sha']==heads[b] for b in heads)
 run('git','push','origin',f'{commit}:refs/heads/release/dev')
 assert manifest('main')==main and manifest('release/public')==public and manifest('release/dev')==dev+row
 print(f'DEV VERIFIED {BUILD} {VERSION} source={source} dll_sha256={dll_hash} installer_sha256={setup_hash} URL={actual["html_url"]}')
