param(
  [string]$WorkRoot = (Join-Path $env:LOCALAPPDATA 'WouffTogether\SDKUpdater'),
  [switch]$Force
)
$ErrorActionPreference='Stop'
$revision='a028f65f6250cf8408f5afb84aa6e3221bce93b4'
$origin='https://github.com/Encryqed/Dumper-7.git'
function Invoke-Checked([string]$Exe,[string[]]$Arguments){
    & $Exe @Arguments | Out-Host
    if($LASTEXITCODE -ne 0){throw "$Exe failed ($LASTEXITCODE)."}
}
$git=(Get-Command git.exe -ErrorAction Stop).Source
$vswhere=Join-Path ([Environment]::GetEnvironmentVariable('ProgramFiles(x86)')) 'Microsoft Visual Studio\Installer\vswhere.exe'
if(!(Test-Path -LiteralPath $vswhere)){throw 'Install Visual Studio C++ Build Tools.'}
$vs=(& $vswhere -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath | Select-Object -First 1)
if(!$vs){throw 'Visual Studio C++ Build Tools not found.'}
$msbuild=Join-Path $vs 'MSBuild\Current\Bin\MSBuild.exe'
if(!(Test-Path -LiteralPath $msbuild)){throw 'MSBuild not found.'}
$WorkRoot=[IO.Path]::GetFullPath($WorkRoot)
$adapterSha=(Get-FileHash -LiteralPath $PSCommandPath -Algorithm SHA256).Hash
$compilerVersion=(Get-Item -LiteralPath $msbuild).VersionInfo.FileVersion
$toolset=if($vs -match '\\2022\\'){'v143'}else{'v145'}
$target=Join-Path $WorkRoot ("dumper-"+$revision.Substring(0,12)+"-"+$adapterSha.Substring(0,12)+"-"+$toolset)
$dll=Join-Path $target 'Dumper-7.dll'
$proof=Join-Path $target 'build.json'
if(-not $Force -and (Test-Path -LiteralPath $dll) -and (Test-Path -LiteralPath $proof)){
    $meta=Get-Content -LiteralPath $proof -Raw | ConvertFrom-Json
    if($meta.revision -eq $revision -and $meta.target -eq 'ChainedTogether-Win64-Shipping.exe' -and
       $meta.adapter_sha256 -eq $adapterSha -and $meta.compiler_version -eq $compilerVersion -and $meta.toolset -eq $toolset -and
       $meta.sha256 -eq (Get-FileHash -LiteralPath $dll -Algorithm SHA256).Hash){
        Write-Output $dll;return
    }
}
New-Item -ItemType Directory -Force -Path $target | Out-Null
$src=Join-Path $target ('source-'+[guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Path $src | Out-Null
Write-Host 'Building the pinned Chained Together Dumper-7 locally...'
Invoke-Checked $git @('-C',$src,'init')
Invoke-Checked $git @('-C',$src,'remote','add','origin',$origin)
Invoke-Checked $git @('-C',$src,'fetch','--depth','1','origin',$revision)
Invoke-Checked $git @('-C',$src,'checkout','--detach','FETCH_HEAD')
if((& $git -C $src rev-parse HEAD).Trim() -ne $revision){throw 'Dumper source revision mismatch.'}
# Local-only adaptation: this build refuses to load in any other executable.
$main=Join-Path $src 'Dumper\main.cpp'
$code=[IO.File]::ReadAllText($main)
$anchor="case DLL_PROCESS_ATTACH:"
if($code.IndexOf($anchor) -lt 0 -or $code.IndexOf($anchor) -ne $code.LastIndexOf($anchor)){throw 'Upstream loader entry point changed.'}
$guard=@'
case DLL_PROCESS_ATTACH:
    {
        wchar_t exe[32768]{};
        const DWORD size=GetModuleFileNameW(nullptr,exe,32768);
        if(!size||size>=32768)return FALSE;
        const wchar_t* name=wcsrchr(exe,L'\\');
        if(!name||_wcsicmp(name+1,L"ChainedTogether-Win64-Shipping.exe")!=0)return FALSE;
        wchar_t module_path[32768]{};
        const DWORD module_size=GetModuleFileNameW(hModule,module_path,32768);
        if(!module_size||module_size>=32768)return FALSE;
        wchar_t* last=wcsrchr(module_path,L'\\');
        if(!last||wcscpy_s(last+1,32768-static_cast<size_t>(last+1-module_path),L"Dumper-7.ini")!=0)return FALSE;
        const DWORD attr=GetFileAttributesW(module_path);
        if(attr==INVALID_FILE_ATTRIBUTES||(attr&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT)))return FALSE;
    }
'@
# Keep the rest of the upstream generator intact (including mappings).
$code=$code.Replace($anchor,$guard)
$code="#include <cwchar>" + [Environment]::NewLine + $code
[IO.File]::WriteAllText($main,$code,[Text.UTF8Encoding]::new($false))
# Dedicated capture must read only its sidecar config, not an unrelated
# working-directory or global Dumper-7.ini. Pinned upstream anchors fail closed.
$settingsPath=Join-Path $src 'Dumper\Settings.cpp'
$settings=[IO.File]::ReadAllText($settingsPath)
$localPattern='(?m)^[ \t]*const fs::path LocalPath = fs::current_path\(\) / "Dumper-7\.ini";\r?\n[ \t]*if \(fs::exists\(LocalPath\)\)\r?\n[ \t]*return LocalPath\.string\(\);\r?\n'
$globalPattern='(?m)^[ \t]*if \(fs::exists\(Settings::GlobalConfigPath\)\)\r?\n[ \t]*return Settings::GlobalConfigPath;\r?\n'
foreach($pattern in @($localPattern,$globalPattern)){
    if([regex]::Matches($settings,$pattern).Count -ne 1){throw 'Upstream config resolver changed; inspect before building.'}
    $settings=[regex]::Replace($settings,$pattern,'')
}
[IO.File]::WriteAllText($settingsPath,$settings,[Text.UTF8Encoding]::new($false))

$out=Join-Path $src 'compiled'
New-Item -ItemType Directory -Path $out | Out-Null
$project=Join-Path $src 'Dumper\Dumper.vcxproj'
$buildArgs=@($project,'/m','/p:Configuration=Release','/p:Platform=x64',("/p:OutDir=$out/"),'/p:WarningLevel=0')
# The pinned project defaults to v145 (VS 2026); VS 2022 can be tried
# with its installed v143 toolset. Build failures stop; no unverified DLL is cached.
$buildArgs+= "/p:PlatformToolset=$toolset"
Invoke-Checked $msbuild $buildArgs
$built=Join-Path $out 'Dumper-7.dll'
if(!(Test-Path -LiteralPath $built -PathType Leaf)){throw 'Dumper-7.dll was not produced.'}
Copy-Item -LiteralPath $built -Destination $dll -Force
@{revision=$revision;target='ChainedTogether-Win64-Shipping.exe';sha256=(Get-FileHash -LiteralPath $dll -Algorithm SHA256).Hash;origin=$origin;adapter_sha256=$adapterSha;compiler_version=$compilerVersion;toolset=$toolset} |
    ConvertTo-Json | Set-Content -LiteralPath $proof -Encoding UTF8
Write-Output $dll
