"""One-shot, owner-approved combined Race and profile update.
Run only after native Windows, portable JSON and installer CI succeed;
never promote the separate Dev Race candidate or rebuild the release.
"""
import base64, hashlib, io, json, os, pathlib, shutil, struct, subprocess, sys, tempfile, zipfile
ROOT=pathlib.Path.cwd();REPO='w0uFF/w0uFF-Together';BUILD='DEV-37-11';VERSION='0.9.3-beta.9';TAG='dev-37-11';BASE='14f894ce878a073c354aa44b6402e80cfdc8d59a';OLD_TAG='dev-37-10'
OLD_DLL='288e6a6a22d69e560b515165b5753ea088e507bb38acbeedc077c0beacc38946';OLD_EXE='f6cdfcf9c0bf044919d82d447e0357c9a98760db8da7ff9a03b9cde169b78dc7'
PAKS={'ChainedTogether-BHop-Strict-Revert-GPT-v03_P.pak':'519db5c0eae456cf19394952fdce19d7b55a28163bcb8dfa8c9073a283428cd8','ChainedTogether-Race-1to4-GPT_P.pak':'db6d7a2294ecd401c8eae050cb82ef7773ff2db93d7b014a6397e93aa2776aee','JnkProd-BHop_P.pak':'159ab82369962dbcb379bc5e7e2d83b407d473d1efbf32102ecc9bd4bc04767a'}
def run(*args,cwd=ROOT):return subprocess.check_output(args,cwd=cwd,text=True).strip()
def api(path,*args):return json.loads(run('gh','api',f'repos/{REPO}/{path}',*args))
def sha(data):return hashlib.sha256(data).hexdigest()
def manifest(branch):return base64.b64decode(api('contents/downloads/updates-v1.tsv','-X','GET','-f','ref='+branch)['content'])
def last(m):return [x for x in m.decode().splitlines() if x.startswith('DEV-')][-1]
def decode_setup(data):
 assert data[:2]==b'MZ' and data[-8:]==b'WOUFFV4!';n=struct.unpack_from('<Q',data,len(data)-16)[0];payload=data[-48-n:-48];assert len(payload)==n and hashlib.sha256(payload).digest()==data[-48:-16];return data[:-48-n],payload
source=run('git','rev-parse','HEAD');assert source=='bd75b4dc2e90aa1b1a40a9e00b87cd59f3cbddcb' and os.environ['GITHUB_REF_NAME']=='dev/publish-beta37-race-perf'
ci=api('actions/runs/52632473779');assert ci['head_sha']==source and ci['status']=='completed' and ci['conclusion']=='success'
jobs=api('actions/runs/52632473779/jobs')['jobs']
for name in ['portable','windows','profile_installer']:assert any(j['name']==name and j['conclusion']=='success' for j in jobs)
artifacts=api('actions/runs/52632473779/artifacts')['artifacts']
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
assert last(public).startswith('DEV-37-10\t27499314\t'+OLD_DLL+'\t'+OLD_EXE+'\t'),'Public candidate changed; abort'
assert last(dev).startswith('DEV-37-10\t27499314\t'+OLD_DLL+'\t'+OLD_EXE+'\t'),'Dev candidate changed; abort'
assert BUILD.encode() not in public and BUILD.encode() not in dev
heads={b:api('git/ref/heads/'+b)['object']['sha'] for b in ['main','release/public','release/dev']}
old=api('releases/tags/'+OLD_TAG);assert api('git/ref/tags/'+OLD_TAG)['object']['sha']==BASE
with tempfile.TemporaryDirectory() as tmp:
 tmp=pathlib.Path(tmp); prior=tmp/'prior';prior.mkdir();assets=tmp/'release';assets.mkdir();kit=tmp/'kit';kit.mkdir()
 run('gh','release','download',OLD_TAG,'--repo',REPO,'--dir',str(prior))
 old_exe=f'WouffTogether-Setup-0.9.3-beta.8.exe';assert sha((prior/old_exe).read_bytes())==OLD_EXE
 for name,digest in {**PAKS,old_exe:OLD_EXE,'d3d12.dll':OLD_DLL}.items():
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
  for n in ('src/features/settings_profiles_store.hpp','src/features/global_preferences_json.hpp','src/gui/gui.cpp','tests/settings_profiles_json_test.cpp','src/features/ghost_session.hpp','src/gui/native_full_reset.cpp','tests/ghost_session_test.cpp'):
   assert z.read('w0uFF-Together/'+n).replace(b'\r\n',b'\n')==(ROOT/'next/overlay'/n).read_bytes().replace(b'\r\n',b'\n')
 shutil.copyfile(dll,kit/'d3d12.dll');(kit/'DLLSHA256.txt').write_text(dll_hash+'\n')
 (tmp/'public.tsv').write_bytes(public);(tmp/'dev.tsv').write_bytes(dev)
 run(sys.executable,'next/overlay/installer/v4/refresh_wouff_backup_hashes.py','--installer',str(kit/'Install-Wouff-Together.ps1'),'--public',str(tmp/'public.tsv'),'--dev',str(tmp/'dev.tsv'),'--expected-build',BUILD)
 setup=assets/f'WouffTogether-Setup-{VERSION}.exe';run(sys.executable,'next/overlay/installer/v4/build_wouff_setup.py','--stub',str(tmp/'stub.exe'),'--kit',str(kit),'--out',str(setup));shutil.copyfile(setup,assets/f'WouffTogether-Setup-{BUILD}.exe')
 stub2,payload2=decode_setup(setup.read_bytes());assert stub2==stub
 with zipfile.ZipFile(io.BytesIO(payload2)) as z:
  assert z.testzip() is None and set(z.namelist())==expected
  for n in expected:assert z.read(n)==(kit/n).read_bytes()
 for n in PAKS:
  if n!='ChainedTogether-Race-1to4-GPT_P.pak':shutil.copyfile(prior/n,assets/n)
 shutil.copyfile(dll,assets/dll.name);shutil.copyfile(rebuilt,assets/rebuilt.name)
 checks={p.name:sha(p.read_bytes()) for p in assets.iterdir()};(assets/'SHA256SUMS.txt').write_text(''.join(f'{checks[n]}  {n}\n' for n in sorted(checks)))
 notes='''## Performance and Race availability

- Race modifications are temporarily Dev-only. Public launcher safely backs up an installed approved Race PAK before launching. Native Race is unchanged. The Race payload is retained only in the shared installer's inactive Dev profile cache; no new standalone Race PAK is published.
- Ghost recording captures animation poses only when an actual sample is due, preserving the existing cadence and format. No projection work when no ghosts are visible.
- DLL-only users with external tools: remove the known Race PAK from active Paks before launching Public. Existing ghosts and B-Hop profiles remain supported.
- Windows build, portable tests and installer fixtures verified. In-game FPS and recording/playback validation pending. Supported Steam build: **27499314**.
'''
 (tmp/'notes.md').write_text(notes);setup_hash=sha(setup.read_bytes());row=f'# WOUFF_PUBLIC_VERSION\t{BUILD}\t{VERSION}\n# WOUFF_UPDATE_SUMMARY\t{BUILD}\tRace modifications temporarily Dev only. | Ghost recording pose capture optimized without reducing sample cadence.\n{BUILD}\t27499314\t{dll_hash}\t{setup_hash}\t{setup.stat().st_size}\n'.encode()
 # Stage the exact immutable package as a prerelease, never rebuild for Public.
 run('gh','release','create',TAG,'--repo',REPO,'--target',source,'--prerelease','--latest=false','--title',f'Wouff Together {VERSION} (Performance update)','--notes-file',str(tmp/'notes.md'),*(str(p) for p in sorted(assets.iterdir())))
 actual=api('releases/tags/'+TAG);assert actual['prerelease'] and not actual['draft'] and api('git/ref/tags/'+TAG)['object']['sha']==source
 assert {a['name'] for a in actual['assets']}=={p.name for p in assets.iterdir()}
 for a in actual['assets']:assert a['digest']=='sha256:'+sha((assets/a['name']).read_bytes()) and a['size']==(assets/a['name']).stat().st_size
 verify=tmp/'verify';verify.mkdir();run('gh','release','download',TAG,'--repo',REPO,'--dir',str(verify));assert all((verify/p.name).read_bytes()==p.read_bytes() for p in assets.iterdir())
 # Owner explicitly approved Public availability. This combined build supersedes both previous channels.
 assert all(api('git/ref/heads/'+b)['object']['sha']==heads[b] for b in heads)
 assert manifest('main')==main and manifest('release/public')==public and manifest('release/dev')==dev
 run('git','config','user.name','github-actions[bot]');run('git','config','user.email','41898282+github-actions[bot]@users.noreply.github.com')
 run('git','fetch','--depth=1','origin',*[f'+refs/heads/{b}:refs/remotes/origin/{b}' for b in ['main','release/public','release/dev']])
 refs=[]
 for b in ['main','release/public','release/dev']:
  assert run('git','rev-parse','origin/'+b)==heads[b]
  w=tmp/('work-'+b.replace('/','-'));run('git','worktree','add','--detach',str(w),heads[b]);m=w/'downloads/updates-v1.tsv';prior_manifest=dev if b=='release/dev' else public;assert m.read_bytes()==prior_manifest;m.write_bytes(prior_manifest+row)
  r=w/'README.md';s=r.read_text().replace('0.9.3-beta.8',VERSION).replace(OLD_TAG,TAG);s=s.replace('unlock native Race Mode for **1–4 players (solo, 1v1, 2v1 or 2v2)**','unlock native Race Mode for **1–4 players (Dev only)**').replace('| **Race Unlock PAK** |','| **Race Unlock PAK (Dev only)** |').replace('| **Race Mode** |','| **Race Mode (Dev only)** |').replace('| Race | **Restart Race** |','| Race (Dev only) | **Restart Race** |').replace('keep your Race/B-Hop PAKs.','keep your B-Hop PAKs; Race PAK is Dev only.').replace('select the DLL, Race Unlock and the corresponding B-Hop profile.','select the DLL and the corresponding B-Hop profile (Race Unlock is only available in Dev).').replace('Race Unlock is independent and can be used alongside either profile.','Race Unlock is independent and can be used alongside either profile in Dev only.').replace('| Run a private race |','| Run a private race (Dev only) |');s=s.replace('**Public beta:', '**Race mods are temporarily Dev-only. Public users should remove the known Race PAK before launching; the updated launcher does this automatically. Native Race is unaffected.**\n\n**Public beta:');s='\n'.join(line for line in s.split('\n') if b=='release/dev' or ('Download Race Unlock PAK' not in line and not line.startswith('- [Race Unlock PAK]')));s=s.replace(f'/releases/download/{TAG}/ChainedTogether-Race-1to4-GPT_P.pak',f'/releases/download/{OLD_TAG}/ChainedTogether-Race-1to4-GPT_P.pak') if b=='release/dev' else s;r.write_text(s)
  h=w/'docs/DEVELOPMENT_HISTORY.md';h.write_text(h.read_text().rstrip()+f'\n\n- {VERSION} ({BUILD}): performance and Race availability release. Source `{source}`; DLL SHA-256 `{dll_hash}`; installer SHA-256 `{setup_hash}`. Both channels use the exact same candidate; live gameplay verification pending.\n')
  n=w/'docs/release-notes'/f'{TAG}.md';n.parent.mkdir(parents=True,exist_ok=True);n.write_text(notes)
  shutil.copyfile(ROOT/'docs/JSON_CONFIGURATION.md',w/'docs/JSON_CONFIGURATION.md')
  shutil.copyfile(ROOT/'docs/CONFIG_AUDIT.md',w/'docs/CONFIG_AUDIT.md')
  run('git','add','README.md','downloads/updates-v1.tsv','docs/DEVELOPMENT_HISTORY.md','docs/JSON_CONFIGURATION.md','docs/CONFIG_AUDIT.md',str(n.relative_to(w)),cwd=w);run('git','commit','-m',f'Promote exact {VERSION} JSON configuration release ({b})',cwd=w);refs.append(f'{run("git","rev-parse","HEAD",cwd=w)}:refs/heads/{b}')
 assert all(api('git/ref/heads/'+b)['object']['sha']==heads[b] for b in heads)
 run('git','push','--atomic','origin',*refs)
 assert manifest('main')==public+row and manifest('release/public')==public+row and manifest('release/dev')==dev+row
 print(f'PUBLIC VERIFIED {BUILD} {VERSION} source={source} dll_sha256={dll_hash} installer_sha256={setup_hash} URL={actual["html_url"]}')

