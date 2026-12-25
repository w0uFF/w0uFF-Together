"""Reconstruct the owner-provided current generated SDK from reviewed delta.
No cooked game assets or original executable are shipped.
"""
from pathlib import Path
import hashlib,io,shutil,subprocess,tarfile,tempfile
root=Path('w0uFF-Together')
sdk=next((root/'src').glob('Dumper-*'))/'CppSDK'
def hash_file(path):
    with path.open('rb') as f:return hashlib.file_digest(f,'sha256').hexdigest()
delta=Path('next/current-sdk.zst')
assert hash_file(delta)=='04f85d7aab10b54c3fc7ff6beadc607c4fce22739920cdbedc3ee9cbe668546c'
with tempfile.TemporaryDirectory() as temp:
    temp=Path(temp);old=temp/'old.tar';new=temp/'new.tar';staged=temp/'staged';staged.mkdir()
    with tarfile.open(old,'w',format=tarfile.GNU_FORMAT) as tar:
        for p in sorted(sdk.rglob('*')):
            if not p.is_file():continue
            data=p.read_bytes().replace(b'\r\n',b'\n')
            info=tarfile.TarInfo(p.relative_to(sdk).as_posix());info.size=len(data);info.mode=0o644
            tar.addfile(info,io.BytesIO(data))
    assert hash_file(old)=='6805047ec93c7ad562b1228fe743e68bd5e5263af5939ae1340f7f5fa902c5e3','Unexpected SDK base'
    subprocess.run(['zstd','-qd',f'--patch-from={old}',str(delta),'-o',str(new)],check=True)
    assert hash_file(new)=='b327623157c8df8e5a1dfd568f8d218c8dc871383418adb85475ab6ad59bb7e3'
    with tarfile.open(new,'r') as tar:
        for item in tar.getmembers():
            path=Path(item.name)
            assert item.isfile() and not path.is_absolute() and '..' not in path.parts
            target=staged/path;target.parent.mkdir(parents=True,exist_ok=True)
            data=tar.extractfile(item);assert data is not None
            target.write_bytes(data.read())
    assert (staged/'SDK/Basic.hpp').is_file()
    # Dumper emitted two identical C++ member names at distinct offsets.
    # Rename only the second declaration and its associated offset assertion.
    import re
    parameter_file=staged/'SDK/PC_Game_parameters.hpp'
    assertions_file=staged/'Assertions.inl'
    parameters=parameter_file.read_text(encoding='utf-8')
    assertions=assertions_file.read_text(encoding='utf-8')
    old_name='Temp_real_Variable_1'
    new_name='Temp_real_Variable_1__sdk_06C8'
    assert new_name not in parameters and new_name not in assertions
    declaration=r'(?m)^([^\n]*\bdouble\s+)Temp_real_Variable_1(;[^\n]*// 0x06C8\(0x0008\)[^\n]*)$'
    parameters,n=re.subn(declaration,lambda m:m.group(1)+new_name+m.group(2),parameters)
    assert n==1,'Unexpected PC_Game duplicate declaration'
    old_assertion="static_assert(offsetof(PC_Game_C_ExecuteUbergraph_PC_Game, Temp_real_Variable_1) == 0x0006C8, \"Member 'PC_Game_C_ExecuteUbergraph_PC_Game::Temp_real_Variable_1' has a wrong offset!\");"
    assert assertions.count(old_assertion)==1,'Unexpected duplicate offset assertion'
    assertions=assertions.replace(old_assertion,old_assertion.replace(old_name,new_name))
    assert 'offsetof(PC_Game_C_ExecuteUbergraph_PC_Game, Temp_real_Variable_1) == 0x000050' in assertions
    parameter_file.write_text(parameters,encoding='utf-8')
    assertions_file.write_text(assertions,encoding='utf-8')
    print('Corrected duplicate PC_Game parameter symbol at 0x06C8; retained both layout assertions.')
    shutil.rmtree(sdk);shutil.copytree(staged,sdk)
# Catch source edits accidentally committed beside the reconstruction tree.
overlay=Path('next/overlay')
for source in overlay.rglob('*'):
    if not source.is_file():continue
    relative=source.relative_to(overlay)
    if relative.parts[0] in ('src','tests') or relative==Path('CMakeLists.txt'):
        assert not relative.is_file(),f'Ignored root source shadow: {relative}. Edit next/overlay instead.'
shutil.copytree(overlay,root,dirs_exist_ok=True)
for source in overlay.rglob('*'):
    if source.is_file():
        relative=source.relative_to(overlay)
        assert hash_file(source)==hash_file(root/relative),f'Runtime overlay mismatch: {relative}'
print('Current SDK reconstructed and verified; runtime overlay applied byte-for-byte.')
