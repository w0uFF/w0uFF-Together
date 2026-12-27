@echo off
setlocal
set "WOUFF_PROBE_SELF=%~f0"
set "WOUFF_PROBE_SELFTEST="
if /i "%~1"=="--selftest" set "WOUFF_PROBE_SELFTEST=1"
powershell.exe -NoLogo -NoProfile -Sta -Command "$raw=[IO.File]::ReadAllText($env:WOUFF_PROBE_SELF);$m=[regex]::Match($raw,'(?m)^:WOUFF_POWERSHELL_BEGIN\r?$');if(-not $m.Success){throw 'Missing test script.'};& ([ScriptBlock]::Create($raw.Substring($m.Index+$m.Length)))"
set "rc=%errorlevel%"
if not defined WOUFF_PROBE_SELFTEST pause
exit /b %rc%
:WOUFF_POWERSHELL_BEGIN
param([switch]$SelfTest)
$ErrorActionPreference='Stop'
Set-StrictMode -Version 2
$Names=@('Lab42_ident_Palette_B.mp4','SM_Ident_4K_2024_update.mp4')
$StateName='WouffIntroVideoProbe-v1'
$Magic='WOUFF_STARTUP_VIDEO_PROBE_V1'
function Kind([string]$Path) {
    try {
        $a=[IO.File]::GetAttributes($Path)
        if($a -band [IO.FileAttributes]::ReparsePoint){return 'unsafe'}
        if($a -band [IO.FileAttributes]::Directory){return 'directory'}
        return 'file'
    }catch{
        $e=$_.Exception
        if($e -is [IO.FileNotFoundException] -or $e -is [IO.DirectoryNotFoundException] -or
           $e.InnerException -is [IO.FileNotFoundException] -or $e.InnerException -is [IO.DirectoryNotFoundException]){return 'missing'}
        return 'unsafe'
    }
}
function Plain-Directory([string]$Path){
    $p=[IO.DirectoryInfo]::new([IO.Path]::GetFullPath($Path))
    while($null-ne$p){if((Kind $p.FullName)-ne'directory'){throw 'A required folder is missing or linked. No unsafe access attempted.'};$p=$p.Parent}
}
function File-Hash([string]$Path){
    if((Kind $Path)-ne'file'){throw "Expected a regular file: $([IO.Path]::GetFileName($Path))"}
    $f=[IO.File]::Open($Path,[IO.FileMode]::Open,[IO.FileAccess]::Read,[IO.FileShare]::Read)
    try{
        $h=[Security.Cryptography.SHA256]::Create()
        try{return [BitConverter]::ToString($h.ComputeHash($f)).Replace('-','').ToLowerInvariant()}finally{$h.Dispose()}
    }finally{$f.Dispose()}
}
function Write-Journal([string]$Path,$Record){
    $bytes=[Text.Encoding]::UTF8.GetBytes(($Record|ConvertTo-Json -Depth 4 -Compress))
    $f=[IO.File]::Open($Path,[IO.FileMode]::CreateNew,[IO.FileAccess]::Write,[IO.FileShare]::None)
    try{$f.Write($bytes,0,$bytes.Length);$f.Flush($true)}finally{$f.Dispose()}
}
function Game-Running {
    return [bool](Get-Process -Name 'ChainedTogether','ChainedTogether-Win64-Shipping' -ErrorAction SilentlyContinue)
}
function Ensure-GameClosed {
    if(Game-Running){throw 'Game is running. Close it normally first; original backups retained.'}
}
function Movie-Path([string]$Content,[string]$Name){return Join-Path (Join-Path $Content 'Movies') $Name}
function Get-Journal([string]$Content){
    $state=Join-Path $Content $StateName;Plain-Directory $state
    $j=Join-Path $state 'state.json'
    if((Kind $j)-ne'file' -or ([IO.FileInfo]::new($j)).Length-gt 4096){throw 'Missing or invalid recovery journal. No files overwritten.'}
    $r=([IO.File]::ReadAllText($j)|ConvertFrom-Json)
    if($r.magic-cne$Magic -or $r.content-cne$Content -or @($r.files).Count-ne 2){throw 'Unrecognized journal. No files overwritten.'}
    for($i=0;$i-lt 2;$i++){
        if($r.files[$i].name-cne$Names[$i] -or $r.files[$i].sha-notmatch'^[0-9a-f]{64}$'){throw 'Unrecognized journal entries. No files overwritten.'}
    }
    return $r
}
function Restore-Videos([string]$Content){
    Ensure-GameClosed
    Plain-Directory $Content;Plain-Directory (Join-Path $Content 'Movies')
    $state=Join-Path $Content $StateName
    if((Kind $state)-eq'missing'){return 'No pending video test.'}
    $r=Get-Journal $Content
    $count=0;$problems=@()
    foreach($entry in $r.files){
        $src=Movie-Path $Content $entry.name;$backup=Join-Path $state $entry.name
        try{
            Ensure-GameClosed
            $a=Kind $src;$b=Kind $backup
            if($b-eq'file'){
                if((File-Hash $backup)-cne$entry.sha){throw 'Original backup changed; retained.'}
                if($a-ne'missing'){throw 'Steam or another app supplied a file; original retained and existing file NOT overwritten.'}
                [IO.File]::Move($backup,$src)
                if((File-Hash $src)-cne$entry.sha){throw 'Restored file hash mismatch.'}
                $count++
            }elseif($b-eq'missing' -and $a-eq'file' -and (File-Hash $src)-ceq$entry.sha){$count++}
            else{throw 'Missing or changed file; no overwrite attempted.'}
        }catch{$problems+=($entry.name+': '+$_.Exception.Message)}
    }
    if($problems.Count-gt 0){Write-Host "Restored: $count/2";foreach($problem in $problems){Write-Host $problem};throw "Some originals remain in $state. Do not remove the backup."}
    # Delete only the journal we wrote, after both original hashes verify.
    if(@(Get-ChildItem -LiteralPath $state -Force).Count-ne 1){throw "Unexpected contents in $state. Original videos restored; folder retained."}
    [IO.File]::Delete((Join-Path $state 'state.json'))
    [IO.Directory]::Delete($state,$false)
    return 'Restored: 2/2 original videos, SHA-256 verified.'
}
function Move-Videos([string]$Content,[switch]$Fixture){
    Ensure-GameClosed
    Plain-Directory $Content;Plain-Directory (Join-Path $Content 'Movies')
    $state=Join-Path $Content $StateName
    if((Kind $state)-ne'missing'){throw 'Recovery journal already exists. Restore first.'}
    $files=@()
    foreach($name in $Names){
        $p=Movie-Path $Content $name
        if((Kind $p)-ne 'file'){throw "Expected startup movie missing or unsafe: $name. Nothing moved."}
        $files+=@{name=$name;sha=(File-Hash $p)}
    }
    [IO.Directory]::CreateDirectory($state)|Out-Null
    Plain-Directory $state
    Write-Journal (Join-Path $state 'state.json') @{magic=$Magic;content=$Content;files=$files}
    foreach($entry in $files){
        Ensure-GameClosed
        $src=Movie-Path $Content $entry.name;$backup=Join-Path $state $entry.name
        if((Kind $backup)-ne'missing' -or (File-Hash $src)-cne$entry.sha){throw 'Startup movie changed before move; restore required.'}
        [IO.File]::Move($src,$backup)
        if((Kind $src)-ne'missing' -or (File-Hash $backup)-cne$entry.sha){throw 'Startup movie changed during move; restore required.'}
        if($Fixture){throw 'Simulated interruption after first move.'}
    }
}
function Canonical-Path([string]$Path) {
    $full=[IO.Path]::GetFullPath($Path.Replace('/','\'))
    if($full-eq[IO.Path]::GetPathRoot($full)){return $full}
    return $full.TrimEnd('\')
}
function Library-Folders([string]$Root) {
    $dirs=@(Canonical-Path $Root)
    $vdf=Join-Path $Root 'steamapps\libraryfolders.vdf'
    if((Kind $vdf)-eq'file' -and ([IO.FileInfo]::new($vdf)).Length-lt 1MB){
        $text=[IO.File]::ReadAllText($vdf)
        # Match both current nested "path" entries and older indexed entries.
        foreach($m in [regex]::Matches($text,'(?im)^[ \t]*"(?:path|\d+)"[ \t]+"((?:[^"\\]|\\.)+)"[ \t]*\r?$')){
            $p=$m.Groups[1].Value.Replace('\\','\')
            if([IO.Path]::IsPathRooted($p)){$dirs+=Canonical-Path $p}
        }
    }
    return $dirs
}
function Read-Install([string]$Root){
    try{
        $game=Canonical-Path $Root
        $common=Split-Path -Parent $game;$apps=Split-Path -Parent $common
        if((Split-Path -Leaf $common)-ine'common' -or (Split-Path -Leaf $apps)-ine'steamapps'){return}
        $manifest=Join-Path $apps 'appmanifest_2567870.acf'
        if((Kind $manifest)-ne'file' -or ([IO.FileInfo]::new($manifest)).Length-gt 1MB){return}
        Plain-Directory $apps
        $v=[IO.File]::ReadAllText($manifest)
        if($v-notmatch'(?im)^[ \t]*"appid"[ \t]+"2567870"[ \t]*\r?$'){return}
        $m=[regex]::Match($v,'(?im)^[ \t]*"installdir"[ \t]+"([^"\\/:]+)"[ \t]*\r?$')
        if(-not $m.Success -or $m.Groups[1].Value-ine(Split-Path -Leaf $game)){return}
        $project=Join-Path $game 'ChainedTogether'
        $exe=Join-Path $project 'Binaries\Win64\ChainedTogether-Win64-Shipping.exe'
        $content=Join-Path $project 'Content'
        if((Kind $exe)-ne'file' -or (Kind $content)-ne'directory'){return}
        Plain-Directory (Split-Path -Parent $exe);Plain-Directory $content
        $flags=[regex]::Match($v,'(?im)^[ \t]*"StateFlags"[ \t]+"(\d+)"[ \t]*\r?$').Groups[1].Value
        $build=[regex]::Match($v,'(?im)^[ \t]*"buildid"[ \t]+"(\d+)"[ \t]*\r?$').Groups[1].Value
        return @{Game=$game;Content=(Canonical-Path $content);Exe=(Canonical-Path $exe);Flags=$flags;Build=$build}
    }catch{Write-Host 'An invalid or inaccessible Steam candidate was ignored.'}
}
function Discover-Installs([string[]]$SteamRoots){
    $libs=@{};$found=@{}
    foreach($root in $SteamRoots){if($root){foreach($lib in (Library-Folders $root)){$libs[$lib]=$true}}}
    foreach($lib in $libs.Keys){
        $manifest=Join-Path $lib 'steamapps\appmanifest_2567870.acf'
        if((Kind $manifest)-ne'file' -or ([IO.FileInfo]::new($manifest)).Length-gt 1MB){continue}
        Plain-Directory (Split-Path -Parent $manifest)
        $v=[IO.File]::ReadAllText($manifest)
        $m=[regex]::Match($v,'(?im)^[ \t]*"installdir"[ \t]+"([^"\\/:]+)"[ \t]*\r?$')
        if(-not $m.Success -or $m.Groups[1].Value-in @('.','..')){continue}
        $item=Read-Install (Join-Path (Join-Path $lib 'steamapps\common') $m.Groups[1].Value)
        if($item){$found[$item.Game]=$item}
    }
    return @($found.Values|Sort-Object Game)
}
function Running-Install {
    try{
        $p=@(Get-CimInstance Win32_Process -Filter "Name='ChainedTogether-Win64-Shipping.exe'" -ErrorAction Stop)
        if($p.Count-ne 1 -or [string]::IsNullOrWhiteSpace($p[0].ExecutablePath)){return}
        $exe=Canonical-Path $p[0].ExecutablePath
        $game=$exe
        for($i=0;$i-lt 4;$i++){$game=Split-Path -Parent $game}
        $item=Read-Install $game
        if($item -and $item.Exe-ieq$exe){return $item}
    }catch{Write-Host 'Running game location unavailable.'}
}
function Steam-Install{
    $live=Running-Install
    $steam=@()
    foreach($key in @('HKCU:\Software\Valve\Steam','HKLM:\SOFTWARE\WOW6432Node\Valve\Steam','HKLM:\SOFTWARE\Valve\Steam')){
        $r=Get-ItemProperty -LiteralPath $key -ErrorAction SilentlyContinue
        if($null-ne$r){foreach($n in @('SteamPath','InstallPath')){if($r.PSObject.Properties.Name-contains$n -and $r.$n){$steam+=Canonical-Path $r.$n}}}
    }
    foreach($p in @(Get-Process -Name 'steam' -ErrorAction SilentlyContinue)){
        if($p.Path){$steam+=Canonical-Path (Split-Path -Parent $p.Path)}
    }
    $found=@{};foreach($item in (Discover-Installs $steam)){$found[$item.Game]=$item}
    if($live){$found[$live.Game]=$live}
    $list=@($found.Values|Sort-Object Game)
    $pending=@($list|Where-Object{(Kind (Join-Path $_.Content $StateName))-ne'missing'})
    Write-Host "Detected Steam installations: $($list.Count). Pending recovery: $($pending.Count)."
    if($pending.Count-eq 1){return $pending[0]}
    if($pending.Count-gt 1){$list=$pending}
    elseif($live){Write-Host 'Using the currently running game.';return $live}
    if($list.Count-eq 1){return $list[0]}
    if($list.Count-gt 1){
        Write-Host 'Multiple Steam copies found. Select the one to test or recover:'
        for($i=0;$i-lt$list.Count;$i++){Write-Host "$($i+1). $($list[$i].Game)"}
        $answer=Read-Host 'Number (Enter cancels)'
        $n=0;if([int]::TryParse($answer,[ref]$n) -and $n-ge 1 -and $n-le$list.Count){return $list[$n-1]}
        throw 'Installation selection cancelled. Nothing moved.'
    }
    Add-Type -AssemblyName System.Windows.Forms
    $dialog=[Windows.Forms.FolderBrowserDialog]::new()
    $dialog.Description='Select the Chained Together installation folder (Steam > Manage > Browse local files).'
    $dialog.ShowNewFolderButton=$false
    try{
        if($dialog.ShowDialog()-ne[Windows.Forms.DialogResult]::OK){throw 'Installation selection cancelled. Nothing moved.'}
        $item=Read-Install $dialog.SelectedPath
        if(-not$item){throw 'Selected folder is not a validated Steam Chained Together installation. Nothing moved.'}
        return $item
    }finally{$dialog.Dispose()}
}
function Wait-GameClosed([int]$Seconds){
    $end=[DateTime]::UtcNow.AddSeconds($Seconds)
    while(Game-Running){if([DateTime]::UtcNow-ge$end){return $false};Start-Sleep -Milliseconds 500}
    return $true
}
function Run-Probe {
    Write-Host 'Wouff Together - startup logo video test'
    Write-Host 'Temporarily moves only the two known logo MP4s. Originals are verified and restored after the game closes.'
    $install=Steam-Install;$content=$install.Content;$state=Join-Path $content $StateName
    if(Game-Running){Write-Host 'Close Chained Together normally to begin.';if(-not(Wait-GameClosed 120)){throw 'Game still open. Nothing moved.'}}
    $mutex=[Threading.Mutex]::new($false,'Local\WouffIntroVideoProbe2567870')
    $locked=$false
    try{
        try{$locked=$mutex.WaitOne(0)}catch [Threading.AbandonedMutexException]{$locked=$true}
        if(-not$locked){throw 'Another probe is active. Nothing moved.'}
        if((Kind $state)-ne'missing'){Write-Host (Restore-Videos $content);Write-Host 'Previous test recovered. Run again to start a new test.';return}
        if($install.Flags-ne'4'){throw 'Steam reports game is not fully installed or an update is pending. Nothing moved.'}
        if($install.Build-ne'27499314'){throw "Steam build $($install.Build) differs from the verified build 27499314. Nothing moved."}
        # Re-check install immediately before moving.
        $now=Read-Install $install.Game
        if(-not$now -or $now.Content-cne$content -or $now.Flags-ne'4' -or $now.Build-cne$install.Build){throw 'Steam installation changed. Nothing moved.'}
        try{
            Move-Videos $content
            Write-Host 'Both original logo files moved and SHA-256 verified. Steam now opens normally.'
            Write-Host 'Click Play in your normal launcher, observe whether the logo appears, then close the game. Do not update or verify game files during this test.'
            Start-Process 'steam://run/2567870'
            $end=[DateTime]::UtcNow.AddSeconds(150);$started=$false
            do{
                $p=@(Get-Process -Name 'ChainedTogether-Win64-Shipping' -ErrorAction SilentlyContinue)
                if($p.Count-gt 0){$started=$true;break}
                Start-Sleep -Milliseconds 250
            }while([DateTime]::UtcNow-lt$end)
            if($started){
                $exact=($p.Count-eq 1 -and $p[0].Path -and [IO.Path]::GetFullPath($p[0].Path)-ieq$install.Exe)
                $missing=@($Names|Where-Object{(Kind (Movie-Path $content $_))-eq'missing'}).Count
                Write-Host "Shipping process: $(if($exact){'verified'}else{'unverified'}) | Startup files absent: $missing/2"
                Write-Host 'Waiting for Chained Together to close normally...'
                while(Game-Running){Start-Sleep -Milliseconds 500}
            }else{Write-Host 'No game startup observed (cancelled or timed out).'}
        }finally{
            if((Kind $state)-ne'missing'){
                if(-not(Game-Running)){Write-Host (Restore-Videos $content)}
                else{Write-Host 'Original backups retained while game is open. Close it, then rerun this test to restore.'}
            }
        }
    }finally{if($locked){$mutex.ReleaseMutex()};$mutex.Dispose()}
    Write-Host 'Tell us whether the startup logo appeared, and the diagnostic line above.'
}
function Check([bool]$Condition,[string]$Name){if(-not $Condition){throw "FAIL $Name"};Write-Host "PASS $Name"}
function Fixture-Install([string]$Library,[string]$GameName){
    $apps=Join-Path $Library 'steamapps';$game=Join-Path (Join-Path $apps 'common') $GameName
    $project=Join-Path $game 'ChainedTogether';$win=Join-Path $project 'Binaries\Win64'
    [IO.Directory]::CreateDirectory($win)|Out-Null
    [IO.Directory]::CreateDirectory((Join-Path $project 'Content\Movies'))|Out-Null
    [IO.File]::WriteAllText((Join-Path $win 'ChainedTogether-Win64-Shipping.exe'),'fixture')
    $lines=@('"AppState"','{','   "appid"   "2567870"',('   "installdir"    "'+$GameName+'"'),'   "StateFlags"    "4"','   "buildid"    "27499314"','}')
    [IO.File]::WriteAllLines((Join-Path $apps 'appmanifest_2567870.acf'),$lines)
    return Canonical-Path $game
}
function Test-Discovery([string]$Root){
    $default=Join-Path $Root 'Steam';$alternate=Join-Path $Root 'Alternate Steam Library'
    $g1=Fixture-Install $default 'Chained Together'
    $g2=Fixture-Install $alternate 'Chained Together'
    $vdf=Join-Path $default 'steamapps\libraryfolders.vdf'
    $dp=$default.Replace('\','\\');$ap=$alternate.Replace('\','\\')
    $lines=@('"libraryfolders"','{','   "0"','   {',('      "path"    "'+$dp+'"'),'      "apps"','      {','          "2567870"   "123456"','      }','   }','   "1"','   {',('      "path"    "'+$ap+'"'),'   }','}')
    [IO.File]::WriteAllLines($vdf,$lines)
    $found=@(Discover-Installs @($default,$default.ToUpperInvariant(),($default.Replace('\','/')+'/')))
    Check ($found.Count-eq 2) 'modern VDF default and alternate; duplicates deduplicated'
    Check (@($found|Where-Object{$_.Game-ieq$g1}).Count-eq 1 -and @($found|Where-Object{$_.Game-ieq$g2}).Count-eq 1) 'two independent valid copies retained'
    $m=Read-Install $g2
    Check ($m.Flags-eq'4' -and $m.Build-eq'27499314') 'actual appmanifest fields read'
    [IO.File]::Delete((Join-Path $default 'steamapps\appmanifest_2567870.acf'))
    $found=@(Discover-Installs @($default))
    Check ($found.Count-eq 1 -and $found[0].Game-ieq$g2) 'alternate only'
    [IO.File]::WriteAllLines($vdf,@('"LibraryFolders"','{',('   "1"    "'+$ap+'"'),'}'))
    $found=@(Discover-Installs @($default))
    Check ($found.Count-eq 1 -and $found[0].Game-ieq$g2) 'legacy VDF'
    Check (-not(Read-Install (Join-Path $Root 'invalid'))) 'invalid picker folder rejected'
}
function Run-SelfTest{
    $root=Join-Path ([IO.Path]::GetTempPath()) ('wouff-video-probe-'+[guid]::NewGuid().ToString('N'))
    $movies=Join-Path $root 'Movies';$state=Join-Path $root $StateName
    [IO.Directory]::CreateDirectory($movies)|Out-Null
    $p1=Movie-Path $root $Names[0];$p2=Movie-Path $root $Names[1];$other=Movie-Path $root 'OtherVideo.mp4'
    try{
        [IO.File]::WriteAllText($p1,'A-original');[IO.File]::WriteAllText($p2,'B-original');[IO.File]::WriteAllText($other,'not touched')
        $h1=File-Hash $p1;$h2=File-Hash $p2;$h3=File-Hash $other
        Move-Videos $root
        Check ((Kind $p1)-eq'missing' -and (Kind $p2)-eq'missing' -and (File-Hash $other)-ceq$h3) 'only exact startup files moved'
        Check ((File-Hash (Join-Path $state $Names[0]))-ceq$h1 -and (File-Hash (Join-Path $state $Names[1]))-ceq$h2) 'original bytes retained'
        [void](Restore-Videos $root)
        Check ((File-Hash $p1)-ceq$h1 -and (File-Hash $p2)-ceq$h2 -and (Kind $state)-eq'missing') 'exact restore'
        $failed=$false;try{Move-Videos $root -Fixture}catch{$failed=$true}
        Check ($failed -and (Kind $p1)-eq'missing' -and (Kind $p2)-eq'file') 'interruption after first move'
        [void](Restore-Videos $root)
        Check ((File-Hash $p1)-ceq$h1 -and (File-Hash $p2)-ceq$h2) 'partial move recovered'
        Move-Videos $root
        [IO.File]::WriteAllText($p1,'Steam updated')
        $failed=$false;try{[void](Restore-Videos $root)}catch{$failed=$true}
        Check ($failed -and [IO.File]::ReadAllText($p1)-ceq'Steam updated' -and (File-Hash (Join-Path $state $Names[0]))-ceq$h1 -and (File-Hash $p2)-ceq$h2) 'concurrent update never overwritten; backup intact'
        [IO.File]::Delete($p1);[void](Restore-Videos $root)
        Check ((File-Hash $p1)-ceq$h1 -and (Kind $state)-eq'missing') 'conflict recovery when replacement removed'
        [IO.File]::Delete($p2);$failed=$false;try{Move-Videos $root}catch{$failed=$true}
        Check ($failed -and (File-Hash $p1)-ceq$h1 -and (Kind $state)-eq'missing') 'missing input no mutation'
        [IO.Directory]::CreateDirectory($p2)|Out-Null;$failed=$false;try{Move-Videos $root}catch{$failed=$true}
        Check ($failed -and (File-Hash $p1)-ceq$h1 -and (Kind $state)-eq'missing') 'directory input no mutation'
        Test-Discovery $root
        Write-Host 'INTRO_VIDEO_PROOF_FIXTURE_PASS'
    }finally{[IO.Directory]::Delete($root,$true)}
}
try{
    if($SelfTest -or $env:WOUFF_PROBE_SELFTEST-eq'1'){Run-SelfTest}else{Run-Probe};exit 0
}catch{
    Write-Host ("Test stopped: "+$_.Exception.Message) -ForegroundColor Yellow
    Write-Host 'If a backup was retained, close Chained Together and rerun this file. No video is deleted or replaced.'
    exit 1
}
