param(
  [string]$GameRoot='',
  [string]$WorkRoot=(Join-Path $env:LOCALAPPDATA 'WouffTogether\SDKUpdater'),
  [switch]$Force,
  [switch]$CheckOnly
)
$ErrorActionPreference='Stop'
$WorkRoot=[IO.Path]::GetFullPath($WorkRoot)
$baseBuild='27499314'
$baseUrl='https://github.com/w0uFF/w0uFF-Together/releases/download/dev-36-95/rebuilt-source.zip'
$baseDigest='b9fbe9da32cd131bcf981fd3239edc7f4e2ea3e43ebcb7599ed9586eace44db6'
$gameExeName='ChainedTogether-Win64-Shipping.exe'
function Read-Install([string]$Root){
    if(!$Root -or !(Test-Path -LiteralPath $Root -PathType Container)){return}
    $rootPath=(Resolve-Path -LiteralPath $Root).Path
    $exe=Join-Path $rootPath "ChainedTogether\Binaries\Win64\$gameExeName"
    if(!(Test-Path -LiteralPath $exe -PathType Leaf)){return}
    $common=Split-Path -Parent $rootPath
    if((Split-Path -Leaf $common) -ne 'common'){return}
    $manifest=Join-Path (Split-Path -Parent $common) 'appmanifest_2567870.acf'
    if(!(Test-Path -LiteralPath $manifest -PathType Leaf)){return}
    $raw=Get-Content -LiteralPath $manifest -Raw
    $appid=[regex]::Matches($raw,'(?im)^\s*"appid"\s+"2567870"\s*$')
    $build=[regex]::Matches($raw,'(?im)^\s*"buildid"\s+"([1-9][0-9]{0,14})"\s*$')
    $dir=[regex]::Matches($raw,'(?im)^\s*"installdir"\s+"([^"\\/]+)"\s*$')
    if($appid.Count -ne 1 -or $build.Count -ne 1 -or $dir.Count -ne 1 -or
       $dir[0].Groups[1].Value -ne (Split-Path -Leaf $rootPath)){return}
    return [pscustomobject]@{Root=$rootPath;Exe=(Resolve-Path -LiteralPath $exe).Path;Manifest=$manifest;Build=$build[0].Groups[1].Value}
}
function Find-Install {
    if($GameRoot){$a=Read-Install $GameRoot;if(!$a){throw 'Selected folder is not the Steam Chained Together installation.'};return $a}
    $steam=@()
    foreach($key in @('HKCU:\Software\Valve\Steam','HKLM:\SOFTWARE\WOW6432Node\Valve\Steam')){
        try{$v=Get-ItemProperty -LiteralPath $key -ErrorAction Stop;foreach($p in @($v.SteamPath,$v.InstallPath)){if($p){$steam+=$p}}}catch{}
    }
    $pf=[Environment]::GetEnvironmentVariable('ProgramFiles(x86)')
    if($pf){$steam+=(Join-Path $pf 'Steam')}
    $libs=@()
    foreach($s in ($steam|Select-Object -Unique)){
        $libs+=$s
        $vdf=Join-Path $s 'steamapps\libraryfolders.vdf'
        if(Test-Path -LiteralPath $vdf -PathType Leaf){
            $raw=Get-Content -LiteralPath $vdf -Raw
            foreach($m in [regex]::Matches($raw,'(?im)^\s*"path"\s+"((?:\\.|[^"])*)"')){
                $libs+=$m.Groups[1].Value.Replace('\\','\')
            }
        }
    }
    $installs=@()
    foreach($lib in ($libs|Select-Object -Unique)){
        $manifest=Join-Path $lib 'steamapps\appmanifest_2567870.acf'
        if(!(Test-Path -LiteralPath $manifest -PathType Leaf)){continue}
        $raw=Get-Content -LiteralPath $manifest -Raw
        $dir=[regex]::Match($raw,'(?im)^\s*"installdir"\s+"([^"\\/]+)"\s*$')
        if(!$dir.Success -or $dir.Groups[1].Value -in @('.','..')){continue}
        $a=Read-Install (Join-Path (Join-Path $lib 'steamapps\common') $dir.Groups[1].Value)
        if($a -and !($installs.Root -contains $a.Root)){$installs+=$a}
    }
    if($installs.Count -eq 1){return $installs[0]}
    if($installs.Count -gt 1){throw 'Multiple Chained Together installs. Run with -GameRoot to choose one.'}
    throw 'Chained Together Steam installation not found.'
}
function Find-GameProcess([string]$Exe){
    $matches=@()
    foreach($p in @(Get-Process -Name 'ChainedTogether-Win64-Shipping' -ErrorAction SilentlyContinue)){
        try{if($p.Path -and [string]::Equals((Resolve-Path -LiteralPath $p.Path).Path,$Exe,[StringComparison]::OrdinalIgnoreCase)){$matches+=$p}}catch{}
    }
    if($matches.Count -gt 1){throw 'More than one matching game process is running.'}
    if($matches.Count -eq 1){return $matches[0]}
}
function Get-Baseline{
    $dir=Join-Path $WorkRoot 'baseline-27499314'
    $zip=Join-Path $dir 'rebuilt-source.zip'
    New-Item -ItemType Directory -Force -Path $dir | Out-Null
    if(!(Test-Path -LiteralPath $zip) -or (Get-FileHash -LiteralPath $zip -Algorithm SHA256).Hash -ne $baseDigest){
        $download=Join-Path $dir ('download-'+[guid]::NewGuid().ToString('N')+'.zip')
        Invoke-WebRequest -UseBasicParsing -Uri $baseUrl -OutFile $download
        if((Get-FileHash -LiteralPath $download -Algorithm SHA256).Hash -ne $baseDigest){throw 'Baseline source checksum mismatch.'}
        Move-Item -LiteralPath $download -Destination $zip -Force
    }
    $extracted=Join-Path $dir ('source-'+[guid]::NewGuid().ToString('N'))
    Expand-Archive -LiteralPath $zip -DestinationPath $extracted
    $sdk=@(Get-ChildItem -LiteralPath $extracted -Recurse -Directory -Filter 'CppSDK')
    if($sdk.Count -ne 1 -or !(Test-Path -LiteralPath (Join-Path $sdk[0].FullName 'SDK\Basic.hpp'))){throw 'Verified baseline SDK not found.'}
    return $sdk[0].FullName
}
$install=Find-Install
Write-Host "Chained Together | Steam build $($install.Build)"
if($CheckOnly){Write-Host "Last supported baseline: $baseBuild";return}
if($install.Build -eq $baseBuild -and !$Force){
    $choice=Read-Host 'No game update detected. Type TEST to capture the current build, or Enter to exit'
    if($choice -ne 'TEST'){return}
}
New-Item -ItemType Directory -Path $WorkRoot -Force | Out-Null
$pythonCmd=Get-Command py.exe -ErrorAction SilentlyContinue
$pythonArgs=@()
if($pythonCmd){$pythonArgs=@('-3')}
else{$pythonCmd=Get-Command python.exe -ErrorAction Stop}
$python=$pythonCmd.Source
& $python @pythonArgs -c "import sys; assert sys.version_info >= (3,11), 'Python 3.11+ required'"
if($LASTEXITCODE -ne 0){throw 'Python 3.11+ required.'}
$cachedDumper=& (Join-Path $PSScriptRoot 'Build-Dumper.ps1') -WorkRoot $WorkRoot
if(!(Test-Path -LiteralPath $cachedDumper -PathType Leaf)){throw 'Build did not return a local dumper.'}
$session=Join-Path $WorkRoot ("capture-"+$install.Build+"-"+[guid]::NewGuid().ToString('N').Substring(0,8))
New-Item -ItemType Directory -Path $session | Out-Null
$dumpDir=Join-Path $session 'dump'
$localDumper=Join-Path $session 'Dumper-7.dll'
$ini=Join-Path $session 'Dumper-7.ini'
$log=Join-Path $session 'dump.log'
foreach($p in @($dumpDir,$localDumper,$log)){
    if($p.Length -ge 240 -or $p -match '[^\x20-\x7e]'){throw 'Choose a short ASCII WorkRoot for the upstream Dumper configuration.'}
}
Copy-Item -LiteralPath $cachedDumper -Destination $localDumper
New-Item -ItemType Directory -Path $dumpDir | Out-Null
@"
[Settings]
SDKNamespaceName=SDK
SDKGenerationPath=$dumpDir
LogFilePath=$log
SleepTimeout=2
DumpKey=0
ShouldAutoUnload=1
ExecuteSDKTestScript=0
"@|Set-Content -LiteralPath $ini -Encoding ASCII
# The dedicated Dumper reads only the sidecar in this session directory.
if(!(Find-GameProcess $install.Exe)){Start-Process 'steam://run/2567870'}
Write-Host 'Select Vanilla in the Wouff launcher. Stay at the main menu; do not join an online session.'
$confirm=Read-Host 'Type DUMP when the game is ready'
if($confirm -ne 'DUMP'){Write-Host 'Capture cancelled. Game files unchanged.';return}
$game=Find-GameProcess $install.Exe
if(!$game){throw 'Matching Chained Together process not found.'}
$beforeHash=(Get-FileHash -LiteralPath $install.Exe -Algorithm SHA256).Hash
if(-not ('ChainedTogetherDumperLoader' -as [type])){Add-Type -Path (Join-Path $PSScriptRoot 'ChainedTogetherDumperLoader.cs')}
[ChainedTogetherDumperLoader]::Load($game.Id,$install.Exe,$localDumper)
$deadline=(Get-Date).AddMinutes(5)
$complete=$false
do {
    if($game.HasExited){throw 'Game closed during SDK generation.'}
    if(Test-Path -LiteralPath $log -PathType Leaf){
        $data=Get-Content -LiteralPath $log -Raw -ErrorAction SilentlyContinue
        if($data -match 'Generating SDK took' -and $data -match 'Unloaded \[Dumper-7\]'){$complete=$true;break}
    }
    Start-Sleep -Seconds 2
}while((Get-Date) -lt $deadline)
if(!$complete){throw "Dumper completion not verified. See local log: $log. Close the game before retrying."}
$sdks=@(Get-ChildItem -LiteralPath $dumpDir -Directory -Recurse -Filter 'CppSDK')
if($sdks.Count -ne 1){throw 'Expected one generated CppSDK.'}
$after=Read-Install $install.Root
if(!$after -or $after.Build -ne $install.Build -or (Get-FileHash -LiteralPath $install.Exe -Algorithm SHA256).Hash -ne $beforeHash){
    throw 'Steam build changed during capture; retry after update completes.'
}
$baseline=Get-Baseline
function Assert-CaptureIdentity {
    $observed=Read-Install $install.Root
    if(!$observed -or $observed.Build -ne $install.Build -or
       (Get-FileHash -LiteralPath $install.Exe -Algorithm SHA256).Hash -ne $beforeHash){
        throw 'Steam build changed after the SDK capture. Do not submit; retry after Steam finishes.'
    }
}
Assert-CaptureIdentity
$output=Join-Path $session 'candidate'
& $python @pythonArgs (Join-Path $PSScriptRoot 'sdk_update.py') prepare --old-sdk $baseline --new-sdk $sdks[0].FullName --game-exe $install.Exe --build-id $install.Build --output $output
if($LASTEXITCODE -ne 0){throw 'SDK candidate blocked; no release changed.'}
Assert-CaptureIdentity
$report=Get-Content -LiteralPath (Join-Path $output 'candidate.json') -Raw|ConvertFrom-Json
if($report.game_exe_sha256 -ne $beforeHash -or $report.steam_build -ne $install.Build){
    throw 'Candidate provenance does not match the captured game. Do not submit.'
}
Write-Host "Candidate prepared: $output"
Write-Host 'No game executable, original PAK or Steam credentials are included.'
Write-Host 'Use the candidate bundle for the SDK candidate CI. A new game build also requires separate PAK checks.'
Start-Process explorer.exe -ArgumentList ('"'+$output+'"')
& (Join-Path $PSScriptRoot 'Submit-Candidate.ps1') -CandidateDir $output -WorkRoot $WorkRoot
