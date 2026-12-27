@echo off
setlocal
set "WOUFF_PROBE_SELF=%~f0"
powershell.exe -NoLogo -NoProfile -Command "$raw=[IO.File]::ReadAllText($env:WOUFF_PROBE_SELF);$m=[regex]::Match($raw,'(?m)^:WOUFF_POWERSHELL_BEGIN\r?$');if(-not $m.Success){throw 'Missing test script.'};& ([ScriptBlock]::Create($raw.Substring($m.Index+$m.Length)))"
set "rc=%errorlevel%"
echo.
pause
exit /b %rc%
:WOUFF_POWERSHELL_BEGIN
param([switch]$SelfTest)
$ErrorActionPreference='Stop'
Set-StrictMode -Version 2
$Limit=8MB
$Magic='WOUFF_INTRO_PROBE_V1'
$StateName='WouffIntroProbe-v1'
$ExpectedSource='5329854b0c1ed982355f7ae749b3c2efa384918d83410c3a6833379ae83e79a1'
$NL=[Environment]::NewLine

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
    while($null -ne $p){if((Kind $p.FullName)-ne 'directory'){throw 'Config location is missing or linked. Nothing changed.'};$p=$p.Parent}
}
function Read-Bytes([string]$Path){
    if((Kind $Path)-ne 'file'){throw 'Expected a regular file; no linked file read.'}
    $f=[IO.File]::Open($Path,[IO.FileMode]::Open,[IO.FileAccess]::Read,[IO.FileShare]::Read)
    try{
        if($f.Length -gt $Limit){throw 'File exceeds the safe test size limit.'}
        $b=New-Object byte[] ([int]$f.Length)
        $n=0;while($n -lt $b.Length){$r=$f.Read($b,$n,$b.Length-$n);if($r-le 0){throw 'File changed while reading.'};$n+=$r}
        return ,$b
    }finally{$f.Dispose()}
}
function Hash-Bytes([byte[]]$Bytes){
    $h=[Security.Cryptography.SHA256]::Create()
    try{return [BitConverter]::ToString($h.ComputeHash($Bytes)).Replace('-','').ToLowerInvariant()}finally{$h.Dispose()}
}
function Write-New([string]$Path,[byte[]]$Bytes){
    $f=[IO.File]::Open($Path,[IO.FileMode]::CreateNew,[IO.FileAccess]::Write,[IO.FileShare]::None)
    try{$f.Write($Bytes,0,$Bytes.Length);$f.Flush($true)}finally{$f.Dispose()}
}
function Decode([byte[]]$Bytes){
    if($Bytes.Length-ge 4 -and (($Bytes[0]-eq 255 -and $Bytes[1]-eq 254 -and $Bytes[2]-eq 0 -and $Bytes[3]-eq 0) -or
       ($Bytes[0]-eq 0 -and $Bytes[1]-eq 0 -and $Bytes[2]-eq 254 -and $Bytes[3]-eq 255))){throw 'Unsupported UTF-32 config; nothing changed.'}
    $e=if($Bytes.Length-ge 2 -and $Bytes[0]-eq 255 -and $Bytes[1]-eq 254){[Text.UnicodeEncoding]::new($false,$false,$true)}
       elseif($Bytes.Length-ge 2 -and $Bytes[0]-eq 254 -and $Bytes[1]-eq 255){[Text.UnicodeEncoding]::new($true,$false,$true)}
       elseif($Bytes.Length-ge 3 -and $Bytes[0]-eq 239 -and $Bytes[1]-eq 187 -and $Bytes[2]-eq 191){[Text.UTF8Encoding]::new($false,$true)}
       else{if([Array]::IndexOf($Bytes,[byte]0)-ge 0){throw 'Unknown non-text config; nothing changed.'};[Text.Encoding]::GetEncoding(28591)}
    # Latin1 is byte-for-byte; UTF8/ANSI without BOM stays unmodified.
    $t=$e.GetString($Bytes)
    if((Hash-Bytes ($e.GetBytes($t)))-cne(Hash-Bytes $Bytes)){throw 'Config encoding could not be preserved safely.'}
    return @{Text=$t;Encoding=$e}
}
function Join-Bytes([byte[]]$A,[byte[]]$B){
    $v=New-Object byte[] ($A.Length+$B.Length)
    [Array]::Copy($A,0,$v,0,$A.Length);[Array]::Copy($B,0,$v,$A.Length,$B.Length)
    return ,$v
}
function Movie-Keys([string]$Text){
    $inMovie=$false;$keys=@()
    foreach($line in ($Text -split '\r\n|\n|\r')){
        $s=$line.Trim().TrimStart([char]0xFEFF)
        if($s -match '^\[([^\]]+)\]$'){$inMovie=$Matches[1] -ieq '/Script/MoviePlayer.MoviePlayerSettings';continue}
        if($inMovie -and $s -match '^[!+\-.]?StartupMovies\s*='){$keys+=,$s}
    }
    return ,$keys
}
function Replace-Checked([string]$Target,[string]$Expected,[byte[]]$Bytes,[string]$State){
    if((Kind $Target)-ne'file' -or (Hash-Bytes (Read-Bytes $Target))-cne$Expected){throw 'Config changed before write; nothing overwritten.'}
    $id=[guid]::NewGuid().ToString('N')
    $tmp=Join-Path $State ("stage-"+$id+".tmp");$backup=Join-Path $State ("displaced-"+$id+".bak")
    Write-New $tmp $Bytes
    try{
        if((Kind $Target)-ne'file' -or (Hash-Bytes (Read-Bytes $Target))-cne$Expected){throw 'Config changed before write; nothing overwritten.'}
        [IO.File]::Replace($tmp,$Target,$backup)
        if((Hash-Bytes (Read-Bytes $backup))-cne$Expected){
            # A concurrent write raced the last check: preserve its bytes.
            if((Kind $Target)-eq'file' -and (Hash-Bytes (Read-Bytes $Target))-ceq(Hash-Bytes $Bytes)){
                [IO.File]::Replace($backup,$Target,(Join-Path $State ("raced-"+$id+".bak")))
            }
            throw 'Concurrent config edit detected; backups retained.'
        }
        if((Hash-Bytes (Read-Bytes $Target))-cne(Hash-Bytes $Bytes)){throw 'Config write could not be verified; backup retained.'}
        [IO.File]::Delete($backup)
    }finally{if((Kind $tmp)-eq'file'){[IO.File]::Delete($tmp)}}
}
function Apply-Probe([string]$Dir){
    Plain-Directory $Dir
    $target=Join-Path $Dir 'Game.ini';$state=Join-Path $Dir $StateName
    if((Kind $state)-ne'missing'){throw 'Previous backup exists; restore first.'}
    $k=Kind $target;if($k -notin @('missing','file')){throw 'Game.ini is not a regular file.'}
    $existed=$k-eq'file'
    [byte[]]$old=@();if($existed){$old=Read-Bytes $target}
    $doc=Decode $old
    if($doc.Text.Contains($Magic)){throw 'Unowned test marker exists; nothing changed.'}
    $token=[guid]::NewGuid().ToString('N')
    $newline=if($doc.Text.Contains([string][char]10) -and -not $doc.Text.Contains($NL)){[string][char]10}else{$NL}
    $blockText=$newline+$newline+";"+$Magic+"_BEGIN_"+$token+$newline+'[/Script/MoviePlayer.MoviePlayerSettings]'+$newline+
         '!StartupMovies=ClearArray'+$newline+'StartupMovies='+$newline+";"+$Magic+"_END_"+$token+$newline
    [byte[]]$block=$doc.Encoding.GetBytes($blockText)
    [byte[]]$patch=Join-Bytes $old $block
    if($patch.Length-gt$Limit){throw 'Config file exceeds the safe test size limit.'}
    [IO.Directory]::CreateDirectory($state)|Out-Null;Plain-Directory $state
    $r=@{magic=$Magic;token=$token;originalExisted=$existed;originalSha=(Hash-Bytes $old);patchSha=(Hash-Bytes $patch);blockSha=(Hash-Bytes $block)}
    Write-New (Join-Path $state 'original.bin') $old
    Write-New (Join-Path $state 'patch.bin') $patch
    Write-New (Join-Path $state 'block.bin') $block
    Write-New (Join-Path $state 'state.json') ([Text.Encoding]::UTF8.GetBytes(($r|ConvertTo-Json -Compress)))
    if($existed){Replace-Checked $target $r.originalSha $patch $state}
    else{
        $tmp=Join-Path $state 'new-config.tmp';Write-New $tmp $patch;[IO.File]::Move($tmp,$target)
        if((Hash-Bytes (Read-Bytes $target))-cne$r.patchSha){throw 'New config verification failed; backup retained.'}
    }
}
function Read-State([string]$State){
    Plain-Directory $State
    $r=([Text.Encoding]::UTF8.GetString((Read-Bytes (Join-Path $State 'state.json')))|ConvertFrom-Json)
    if($r.magic-cne$Magic -or $r.token-notmatch'^[a-f0-9]{32}$' -or $r.originalExisted-isnot[bool]){throw 'Unknown probe state; backup retained.'}
    [byte[]]$old=Read-Bytes (Join-Path $State 'original.bin')
    [byte[]]$patch=Read-Bytes (Join-Path $State 'patch.bin')
    [byte[]]$block=Read-Bytes (Join-Path $State 'block.bin')
    if((Hash-Bytes $old)-cne$r.originalSha -or (Hash-Bytes $patch)-cne$r.patchSha -or (Hash-Bytes $block)-cne$r.blockSha -or
       (Hash-Bytes (Join-Bytes $old $block))-cne$r.patchSha){throw 'Probe backup verification failed.'}
    return @{Info=$r;Old=$old;Patch=$patch;Block=$block}
}
function Clear-State([string]$State){
    foreach($name in @('state.json','original.bin','patch.bin','block.bin')){
        $p=Join-Path $State $name;if((Kind $p)-eq'file'){[IO.File]::Delete($p)}
    }
    if(-not @(Get-ChildItem -LiteralPath $State -Force).Count){[IO.Directory]::Delete($State,$false)}
}
function Restore-Probe([string]$Dir){
    Plain-Directory $Dir
    $target=Join-Path $Dir 'Game.ini';$state=Join-Path $Dir $StateName
    if((Kind $state)-eq'missing'){return 'No pending test.'}
    $s=Read-State $state;$r=$s.Info;$k=Kind $target
    if($k-eq'missing'){
        if($r.originalExisted){throw 'Game.ini disappeared. Original backup retained; no file recreated.'}
        Clear-State $state;return 'Restored: original Game.ini did not exist.'
    }
    if($k-ne'file'){throw 'Game.ini became a linked or non-file path. Backup retained.'}
    [byte[]]$current=Read-Bytes $target;$hash=Hash-Bytes $current
    if($hash-ceq$r.patchSha){
        if($r.originalExisted){Replace-Checked $target $hash $s.Old $state}
        else{
            $taken=Join-Path $state 'removed-config.tmp';[IO.File]::Move($target,$taken)
            if((Hash-Bytes (Read-Bytes $taken))-cne$hash){
                if((Kind $target)-eq'missing'){[IO.File]::Move($taken,$target)}
                throw 'Config changed during restoration. Backup retained.'
            }
            [IO.File]::Delete($taken)
        }
        Clear-State $state;return 'Restored original configuration exactly.'
    }
    if($hash-ceq$r.originalSha){Clear-State $state;return 'Original configuration already restored.'}
    # Decode/encode round-trip checked; remove only our exact marked block
    # while preserving unrelated edits and the original file encoding.
    $doc=Decode $current;$oldDoc=Decode $s.Old
    $exact=$doc.Encoding.GetString($s.Block)
    $i=$doc.Text.IndexOf($exact,[StringComparison]::Ordinal)
    if($i-ge 0){
        if($doc.Text.IndexOf($exact,$i+$exact.Length,[StringComparison]::Ordinal)-ge 0){throw 'Duplicate test block; backup retained.'}
        $new=$doc.Text.Remove($i,$exact.Length)
        Replace-Checked $target $hash ($doc.Encoding.GetBytes($new)) $state
        Clear-State $state;return 'Removed only the test block; other edits preserved.'
    }
    if($doc.Text.Contains($Magic)){throw 'Test marker changed; backup retained.'}
    # Generated config may be rewritten without comments. Only remove the
    # exact empty keys we introduced if there were none beforehand.
    $before=Movie-Keys $oldDoc.Text;$after=Movie-Keys $doc.Text
    if(($before-join'|')-ceq($after-join'|')){Clear-State $state;return 'No test startup values remain; other edits preserved.'}
    if($before.Count-ne 0 -or $after.Count-eq 0){throw 'Different startup settings detected; backup retained, no user edits overwritten.'}
    foreach($key in $after){
        if($key-notmatch'^(?:!StartupMovies\s*=\s*ClearArray|StartupMovies\s*=\s*(?:"")?)$'){throw 'Different startup settings detected; backup retained, no user edits overwritten.'}
    }
    $inMovie=$false;$builder=[Text.StringBuilder]::new()
    foreach($m in [regex]::Matches($doc.Text,'[^\r\n]*(?:\r\n|\n|\r|$)')){
        if($m.Length-eq 0){continue}
        $line=$m.Value;$v=$line.Trim().TrimStart([char]0xFEFF)
        if($v-match'^\[([^\]]+)\]$'){$inMovie=$Matches[1]-ieq'/Script/MoviePlayer.MoviePlayerSettings'}
        if($inMovie -and $v-match'^(?:!StartupMovies\s*=\s*ClearArray|StartupMovies\s*=\s*(?:"")?)$'){continue}
        [void]$builder.Append($line)
    }
    Replace-Checked $target $hash ($doc.Encoding.GetBytes($builder.ToString())) $state
    Clear-State $state;return 'Test startup keys cleared; other game configuration edits preserved.'
}
function Game-Running {return [bool](Get-Process -Name 'ChainedTogether','ChainedTogether-Win64-Shipping' -ErrorAction SilentlyContinue)}
function Shipping-Diagnostic {
    try{
        $items=@(Get-CimInstance Win32_Process -Filter "Name='ChainedTogether-Win64-Shipping.exe'" -ErrorAction Stop)
        if($items.Count-ne 1){Write-Host 'Shipping process diagnostic: unavailable';return}
        $p=$items[0]
        $flag=if([string]::IsNullOrWhiteSpace($p.CommandLine)){'unknown'}elseif($p.CommandLine-match'(?i)(?:^|[\s"])-NoStartupMovies(?=$|[\s"])'){'YES'}else{'NO'}
        $source='unknown';$binary='unknown';$preference='unknown';$movies='unknown'
        if(-not [string]::IsNullOrWhiteSpace($p.ExecutablePath)){
            $win=Split-Path -Parent $p.ExecutablePath;$pref=Join-Path $win 'WouffSkipIntro.txt'
            if((Kind $pref)-eq'missing'){$preference='ON (default)'}
            elseif((Kind $pref)-eq'file'){
                $raw=[Text.Encoding]::ASCII.GetString((Read-Bytes $pref))
                $preference=if($raw-ceq'1'){'ON'}elseif($raw-ceq'0'){'OFF'}else{'invalid'}
            }
            $wrapper=Join-Path $win 'WouffProfileLauncher/v3'
            $sm=Join-Path $wrapper 'WouffSteamLauncher.source.sha256';$bm=Join-Path $wrapper 'WouffSteamLauncher.binary.sha256'
            $exe=Join-Path $wrapper 'WouffSteamLauncher.exe'
            if((Kind $sm)-eq'file'){
                $seen=[Text.Encoding]::ASCII.GetString((Read-Bytes $sm)).Trim()
                $source=if($seen-ceq$ExpectedSource){'beta.20 match'}else{'different'}
            }
            if((Kind $bm)-eq'file' -and (Kind $exe)-eq'file'){
                $seen=[Text.Encoding]::ASCII.GetString((Read-Bytes $bm)).Trim()
                $binary=if($seen-ceq(Hash-Bytes (Read-Bytes $exe))){'verified'}else{'marker mismatch'}
            }
            $project=Split-Path -Parent (Split-Path -Parent $win)
            $m=Join-Path $project 'Content/Movies';$count=0
            foreach($name in @('Lab42_ident_Palette_B.mp4','SM_Ident_4K_2024_update.mp4')){if((Kind (Join-Path $m $name))-eq'file'){$count++}}
            $movies="$count/2 startup logo files found"
        }
        Write-Host "Shipping flag received: $flag | Skip preference: $preference | Launcher source: $source | Binary: $binary | Movies: $movies"
    }catch{Write-Host 'Shipping process diagnostic: unavailable'}
}
function Wait-GameClosed([int]$Seconds){
    $end=[DateTime]::UtcNow.AddSeconds($Seconds)
    while(Game-Running){if([DateTime]::UtcNow-ge$end){return $false};Start-Sleep -Milliseconds 500}
    return $true
}
function Run-Probe {
    Write-Host 'Wouff Together - startup intro test'
    Write-Host 'Only the native startup movie list is temporarily changed. No game installation files are modified.'
    if(Game-Running){Shipping-Diagnostic;Write-Host 'Close Chained Together normally to begin.';if(-not(Wait-GameClosed 120)){throw 'Game still open. Nothing changed.'}}
    $dir=Join-Path $env:LOCALAPPDATA 'ChainedTogether/Saved/Config/Windows'
    Plain-Directory $dir;$state=Join-Path $dir $StateName
    if((Kind $state)-ne'missing'){Write-Host (Restore-Probe $dir);Write-Host 'Previous test recovered. Run this file again to test.';return}
    try{
        Apply-Probe $dir
        Write-Host 'Steam will launch normally. Click Play, observe the startup logo, then close the game to restore your config.'
        Start-Process 'steam://run/2567870'
        $end=[DateTime]::UtcNow.AddSeconds(150);$shipping=$false
        do{
            if(Get-Process -Name 'ChainedTogether-Win64-Shipping' -ErrorAction SilentlyContinue){$shipping=$true;break}
            Start-Sleep -Milliseconds 250
        }while([DateTime]::UtcNow-lt$end)
        if($shipping){
            Shipping-Diagnostic;Write-Host 'Waiting for the game to close normally...'
            while(Game-Running){Start-Sleep -Milliseconds 500}
        }else{Write-Host 'No game startup observed (cancelled or timed out).'}
    }finally{
        if(-not(Game-Running) -and (Kind $state)-ne'missing'){Write-Host (Restore-Probe $dir)}
        elseif((Kind $state)-ne'missing'){Write-Host 'Backup retained. Close the game and run this file again to restore.'}
    }
    Write-Host 'Tell us if the startup logo was skipped, and the diagnostic line above.'
}
function Check([bool]$Condition,[string]$Name){if(-not $Condition){throw "FAIL $Name"};Write-Host "PASS $Name"}
function Run-SelfTest {
    $root=Join-Path ([IO.Path]::GetTempPath()) ('wouff-intro-probe-'+[guid]::NewGuid().ToString('N'))
    [IO.Directory]::CreateDirectory($root)|Out-Null
    try{
        $ini=Join-Path $root 'Game.ini';$state=Join-Path $root $StateName
        $old=[Text.Encoding]::UTF8.GetBytes("[Other]"+$NL+"Keep=123"+$NL)
        Write-New $ini $old;Apply-Probe $root
        Check (([Text.Encoding]::UTF8.GetString((Read-Bytes $ini))).Contains('!StartupMovies=ClearArray')) 'owned block applied'
        [void](Restore-Probe $root);Check ((Hash-Bytes (Read-Bytes $ini))-ceq(Hash-Bytes $old)) 'exact original restored'
        [IO.File]::Delete($ini);Apply-Probe $root;[void](Restore-Probe $root)
        Check ((Kind $ini)-eq'missing') 'originally absent file restored'
        Write-New $ini $old;Apply-Probe $root
        $tail=[Text.Encoding]::UTF8.GetBytes("[NewSettings]"+$NL+"Keep=456"+$NL)
        [IO.File]::AppendAllText($ini,[Text.Encoding]::UTF8.GetString($tail),[Text.UTF8Encoding]::new($false))
        [void](Restore-Probe $root)
        Check ((Hash-Bytes (Read-Bytes $ini))-ceq(Hash-Bytes (Join-Bytes $old $tail))) 'unrelated concurrent edit preserved'
        Apply-Probe $root
        $rewritten=("[Other]","Keep=789","[/Script/MoviePlayer.MoviePlayerSettings]","StartupMovies=","[Unrelated]","Foo=bar","")-join$NL
        [IO.File]::WriteAllText($ini,$rewritten,[Text.UTF8Encoding]::new($false))
        [void](Restore-Probe $root);$restored=[Text.Encoding]::UTF8.GetString((Read-Bytes $ini))
        Check ($restored.Contains('Keep=789') -and $restored.Contains('Foo=bar') -and -not $restored.Contains('StartupMovies=')) 'normalized engine rewrite removes only owned keys'
        Apply-Probe $root
        $foreign=("[Other]","Keep=999","[/Script/MoviePlayer.MoviePlayerSettings]","StartupMovies=UserChoice","")-join$NL
        [IO.File]::WriteAllText($ini,$foreign,[Text.UTF8Encoding]::new($false))
        $failed=$false;try{[void](Restore-Probe $root)}catch{$failed=$true}
        Check ($failed -and (Kind $state)-eq'directory' -and [Text.Encoding]::UTF8.GetString((Read-Bytes $ini))-ceq$foreign) 'ambiguous user startup edit preserved, backup retained'
        [IO.Directory]::Delete($state,$true);[IO.File]::Delete($ini)
        $u=[Text.UnicodeEncoding]::new($false,$true,$true)
        $wide=Join-Bytes ($u.GetPreamble()) ($u.GetBytes("[Other]"+$NL+"Wide=123"+$NL))
        Write-New $ini $wide;Apply-Probe $root;[void](Restore-Probe $root)
        Check ((Hash-Bytes (Read-Bytes $ini))-ceq(Hash-Bytes $wide)) 'UTF-16 BOM restored byte-exact'
        [IO.File]::Delete($ini);[IO.Directory]::CreateDirectory($ini)|Out-Null
        $failed=$false;try{Apply-Probe $root}catch{$failed=$true}
        Check ($failed -and (Kind $ini)-eq'directory') 'non-file config refused'
        Write-Host 'INTRO_CONFIG_PROOF_FIXTURE_PASS'
    }finally{[IO.Directory]::Delete($root,$true)}
}
try{
    if($SelfTest){Run-SelfTest}else{Run-Probe};exit 0
}catch{
    Write-Host ("Test stopped: "+$_.Exception.Message) -ForegroundColor Yellow
    Write-Host 'Any retained backup is in ChainedTogether/Saved/Config/Windows/WouffIntroProbe-v1. No installation file was touched.'
    exit 1
}
