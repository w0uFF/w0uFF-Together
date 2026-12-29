$ErrorActionPreference='Stop'
$root=Join-Path ([IO.Path]::GetTempPath()) ('wouff-profile-v4-fixture-'+[guid]::NewGuid().ToString('N'))
$kit=Join-Path $root 'kit';$profiles=Join-Path $kit 'PakProfiles';$game=Join-Path $root 'steamapps/common/game'
$win=Join-Path $game 'ChainedTogether/Binaries/Win64';$paks=Join-Path $game 'ChainedTogether/Content/Paks'
$source=Join-Path $PSScriptRoot '../next/overlay/profile/v4'
$checks=0
function Check([bool]$ok,[string]$message){if(-not $ok){throw $message};$script:checks++;Write-Host "PASS $message"}
function Hash([string]$path){(Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash.ToLowerInvariant()}
try {
    New-Item -ItemType Directory -Force $profiles,$win,$paks|Out-Null
    New-Item -ItemType File -Path (Join-Path $win 'ChainedTogether-Win64-Shipping.exe')|Out-Null
    $gui=Get-Content -Raw (Join-Path $PSScriptRoot '../next/overlay/src/gui/gui.cpp')
    foreach($script in @('Start-Wouff-Profile.ps1','Apply-Wouff-Profile.ps1')){
        $path=Join-Path $source $script
        Check ($gui.Contains((Hash $path))) "production $script matches DLL pinned digest"
        $tokens=$null;$errors=$null
        [void][System.Management.Automation.Language.Parser]::ParseFile($path,[ref]$tokens,[ref]$errors)
        Check ($errors.Count -eq 0) "production $script parses"
        Copy-Item $path (Join-Path $kit $script)
    }
    $launcherText=Get-Content -Raw (Join-Path $source 'Start-Wouff-Profile.ps1')
    Check ($launcherText.Contains('Check for updates') -and $launcherText.Contains('Vanilla (all off)')) 'manual update and Vanilla controls present'
    Check ($launcherText.Contains("`$intro.Text='Skip game intro'") -and $launcherText.Contains('DLL off: original intro')) 'compact startup intro chooser control and Vanilla tooltip present'
    Check (-not $launcherText.Contains('Startup logos only') -and -not $launcherText.Contains('$introHint') -and $launcherText.Contains('SetToolTip($mod,$introReason)')) 'intro label has no narration row; disabled reason is tooltip only'
    Check ($launcherText.Contains('100069bf4f3edf1edda7bff8f2f57d0b59e59a351ff38dc1cf603cc8c14cb638')) 'beta26 launcher digest remains upgrade-safe'
    Check ($launcherText.Contains('Full (GPT B-Hop)') -and $launcherText.Contains('Full (Claude B-Hop)')) 'full preset buttons present'
    $presetTokens=$null;$presetErrors=$null
    $presetAst=[System.Management.Automation.Language.Parser]::ParseFile((Join-Path $source 'Start-Wouff-Profile.ps1'),[ref]$presetTokens,[ref]$presetErrors)
    $presetDef=$presetAst.Find({param($node) $node -is [System.Management.Automation.Language.FunctionDefinitionAst] -and $node.Name -eq 'Get-QuickPreset'},$true)
    Check ($null -ne $presetDef -and $presetErrors.Count -eq 0) 'preset function parses'
    . ([scriptblock]::Create($presetDef.Extent.Text))
    foreach($name in @('Read-StartupIntroPreference','Save-StartupIntroPreference')){
      $def=$presetAst.Find({param($node) $node -is [System.Management.Automation.Language.FunctionDefinitionAst] -and $node.Name -eq $name},$true)
      Check ($null -ne $def) "launcher intro helper $name parses"
      . ([scriptblock]::Create($def.Extent.Text))
    }
    $probe=Join-Path $root 'intro-choice-probe.txt';$initial=Read-StartupIntroPreference $probe
    Check ($initial.valid -and $initial.value -and $initial.state -eq 'missing') 'launcher missing preference defaults ON without writing'
    Save-StartupIntroPreference $probe $false 'missing'
    Check ((Get-Content -Raw $probe) -ceq '0' -and (Read-StartupIntroPreference $probe).state -eq 'off') 'launcher writes exact menu-compatible OFF byte'
    Save-StartupIntroPreference $probe $true 'off'
    Check ((Get-Content -Raw $probe) -ceq '1') 'launcher writes exact menu-compatible ON byte atomically'
    [IO.File]::WriteAllText($probe,'0');$failed=$false;try{Save-StartupIntroPreference $probe $true 'on'}catch{$failed=$true}
    Check ($failed -and (Get-Content -Raw $probe) -ceq '0') 'concurrent preference change refused without overwrite'
    [IO.File]::WriteAllText($probe,'invalid');$failed=$false;try{Save-StartupIntroPreference $probe $true 'invalid'}catch{$failed=$true}
    Check ($failed -and -not(Read-StartupIntroPreference $probe).valid -and (Get-Content -Raw $probe) -ceq 'invalid') 'malformed preference preserved and fails closed'
    $presetVanilla=Get-QuickPreset 'Vanilla';$presetGpt=Get-QuickPreset 'FullGPT';$presetClaude=Get-QuickPreset 'FullClaude'
    Check (-not $presetVanilla.enabled -and $presetVanilla.request -eq '0 0 0') 'Vanilla preset selects all off'
    Check ($presetGpt.enabled -and $presetGpt.request -eq '1 1 0') 'Full GPT selects DLL plus Race plus GPT'
    Check ($presetClaude.enabled -and $presetClaude.request -eq '1 2 0') 'Full Claude selects DLL plus Race plus Claude'
    Check ($launcherText.Contains('b6ce7ba04679fc2e9807a921086d7b75aacefa46e325bee07726094bd44556a4')) 'previous public startup script is recognized for migration'
    Copy-Item (Join-Path $source 'Start-Wouff-Profile.bat') $kit
    # Public fixture only: substitute synthetic assets and their digests into
    # temporary test copies. Production scripts and owner PAKs are untouched.
    $files=@(
      @('ChainedTogether-Race-1to4-GPT_P.pak','db6d7a2294ecd401c8eae050cb82ef7773ff2db93d7b014a6397e93aa2776aee'),
      @('ChainedTogether-BHop-Strict-Revert-GPT-v03_P.pak','519db5c0eae456cf19394952fdce19d7b55a28163bcb8dfa8c9073a283428cd8'),
      @('JnkProd-BHop_P.pak','159ab82369962dbcb379bc5e7e2d83b407d473d1efbf32102ecc9bd4bc04767a'),
      @('ChainedTogether-Unchained-Private-Practice_P.pak','4257bacebf9bb3e6a7b4869476c122901d038b472bbb2bf20e6f1083497eb113')
    )
    foreach($pair in $files){
      $path=Join-Path $profiles $pair[0];[IO.File]::WriteAllText($path,"synthetic profile fixture: $($pair[0])")
      $digest=Hash $path
      foreach($script in @('Start-Wouff-Profile.ps1','Apply-Wouff-Profile.ps1')){
        $path2=Join-Path $kit $script
        $text=[IO.File]::ReadAllText($path2).Replace($pair[1],$digest)
        [IO.File]::WriteAllText($path2,$text,[Text.UTF8Encoding]::new($false))
      }
    }
    $start=Join-Path $kit 'Start-Wouff-Profile.ps1'
    & $start -GameRoot $game -InstallOnly
    $registered=Join-Path $win 'WouffProfileLauncher/v3/Start-Wouff-Profile.ps1'
    Check (Test-Path $registered -PathType Leaf) 'one-time support installed'
    Check (@(Get-ChildItem $paks -File).Count -eq 0) 'install-only never changes active PAKs'
    $manual=Join-Path $paks 'ChainedTogether-BHop-Strict-Revert-GPT-v03_P.pak'
    Copy-Item (Join-Path $profiles 'ChainedTogether-BHop-Strict-Revert-GPT-v03_P.pak') $manual
    foreach($case in @(@('1 1 0','Wouff_race_P.pak','Wouff_gpt_P.pak'),@('1 2 0','Wouff_race_P.pak','Wouff_jnkprod_P.pak'),@('0 0 0'),@('0 1 1','Wouff_gpt_P.pak'))){
      & $registered -GameRoot $game -StageOnly -UpdateChannel Dev -Selection $case[0] -RememberChoice
      $actual=@(Get-ChildItem $paks -File|ForEach-Object Name|Sort-Object)
      $expected=@($case|Select-Object -Skip 1|Sort-Object)
      Check (($actual -join '|') -ceq ($expected -join '|')) "selection $($case[0]) stages exact desired PAKs"
      $normalized=$case[0].Substring(0,4)+'0'
      Check ((Get-Content -Raw (Join-Path $win 'WouffNextProfile.txt')).Trim() -ceq $normalized) 'request matches normalized applied selection'
    }
    # Legacy known Unchained PAK is backed up; it is never selected.
    Copy-Item (Join-Path $profiles 'ChainedTogether-Unchained-Private-Practice_P.pak') (Join-Path $paks 'Wouff_unchained_P.pak')
    & $registered -GameRoot $game -StageOnly -Selection '0 1 1' -RememberChoice
    Check (-not(Test-Path (Join-Path $paks 'Wouff_unchained_P.pak'))) 'legacy Unchained PAK removed from active directory'
    Check (@(Get-ChildItem $win -Recurse -File -Filter 'Wouff_unchained_P.pak').Count -ge 1) 'legacy Unchained PAK backed up'
    $n=@(Get-ChildItem $win -Directory -Filter 'WouffProfileBackup-*').Count
    & $registered -GameRoot $game -StageOnly -Selection '0 1 1' -RememberChoice
    Check (@(Get-ChildItem $win -Directory -Filter 'WouffProfileBackup-*').Count -eq $n) 'unchanged selection does not duplicate backups'
    Check (@(Get-ChildItem $win -Recurse -File -Filter 'ChainedTogether-BHop-Strict-Revert-GPT-v03_P.pak').Count -ge 2) 'known manually installed original preserved'
    $before=@(Get-ChildItem $paks -File|ForEach-Object Name|Sort-Object)
    $asset=Join-Path $win 'WouffProfileLauncher/v3/PakProfiles/JnkProd-BHop_P.pak'
    [IO.File]::WriteAllText($asset,'altered fixture')
    $failed=$false;try{& $registered -GameRoot $game -StageOnly -Selection '0 2 0' -RememberChoice}catch{$failed=$true}
    Check $failed 'corrupt requested profile refuses apply'
    Check ((@(Get-ChildItem $paks -File|ForEach-Object Name|Sort-Object) -join '|') -ceq ($before -join '|')) 'failed apply preserves installed PAKs'
    Check ((Get-Content -Raw (Join-Path $win 'WouffNextProfile.txt')).Trim() -ceq '0 1 0') 'failed apply preserves the previous request'
    # Restore the known fixture, then exercise the actual start wrapper with a fake game executable (never the installed game).
    Copy-Item (Join-Path $profiles 'JnkProd-BHop_P.pak') $asset -Force
    $flag=Join-Path $win 'WouffShowProfileChooser.txt'
    [IO.File]::WriteAllText($flag,'1')
    & $registered -GameRoot $game -StageOnly -Selection '0 1 1' -RememberChoice
    Check (Test-Path $flag) 'explicit restart preserves requested next-launch chooser'
    Remove-Item -LiteralPath $flag
    $prefPath=Join-Path $win 'WouffLauncherSettings.json'
    $pref=Get-Content -Raw $prefPath|ConvertFrom-Json
    Check (-not $pref.remember) 'deprecated RememberChoice cannot enable a skip'
    $pref.remember=$true
    [IO.File]::WriteAllText($prefPath,($pref|ConvertTo-Json))
    $failed=$false;try{& $registered -GameRoot $game -StageOnly}catch{$failed=$true}
    Check $failed 'old remembered preference cannot stage without explicit selection'
    # A test-only signed-by-fixture hash marker makes the synthetic DLL known.
    $dll=Join-Path $win 'd3d12.dll'
    $disabled=Join-Path $win 'WouffDisabledD3D12.bin'
    [IO.File]::WriteAllText($dll,'fixture-only DLL')
    $dllHash=Hash $dll
    [IO.File]::WriteAllText((Join-Path $win 'WouffInstalledDll.sha256'),$dllHash)
    $wrapperSource=Join-Path $source 'SteamProfileLauncher.cs'
    $wrapper=Join-Path $win 'WouffProfileLauncher/v3/WouffSteamLauncher.exe'
    Add-Type -Path $wrapperSource -OutputAssembly $wrapper -OutputType WindowsApplication -ReferencedAssemblies 'System.dll','System.Windows.Forms.dll'
    Check (Test-Path $wrapper -PathType Leaf) 'Steam wrapper compiles'
    $protocol=Start-Process -FilePath $wrapper -ArgumentList '--test-update-protocol' -Wait -PassThru
    Check ($protocol.ExitCode -eq 0) 'update protocol rejects incompatible patches, unknown installs and malformed metadata'
    # Verify the exact unchanged launcher parser/selector recognizes a
    # numeric major rollover, even with legacy minors above 99.
    $assembly=[Reflection.Assembly]::Load([IO.File]::ReadAllBytes($wrapper))
    $launcherType=$assembly.GetType('SteamProfileLauncher',$true)
    $flags=[Reflection.BindingFlags]'Static,NonPublic'
    $parse=$launcherType.GetMethod('ParseManifest',$flags)
    $select=$launcherType.GetMethod('SelectUpdate',$flags)
    $oldHash='a'*64;$olderHash='b'*64;$newHash='c'*64;$setupHash='d'*64
    $manifest="WOUFF_UPDATES_V1`nDEV-36-105`t27499314`t$oldHash`t$setupHash`t1`nDEV-37-1`t27499314`t$newHash`t$setupHash`t2`nDEV-36-99`t27499314`t$olderHash`t$setupHash`t3"
    $records=$parse.Invoke($null,[object[]]@($manifest))
    $selectArgs=New-Object 'object[]' 3
    $selectArgs[0]=$records;$selectArgs[1]=$oldHash;$selectArgs[2]='27499314'
    $selected=$select.Invoke($null,$selectArgs)
    $versionField=$selected.GetType().GetField('Version',[Reflection.BindingFlags]'Instance,Public,NonPublic')
    Check ($versionField.GetValue($selected) -ceq 'DEV-37-1') 'numeric build rollover upgrades 36-105 to 37-1'
    $selectArgs[1]=$newHash
    Check ($null -eq $select.Invoke($null,$selectArgs)) '37-1 does not downgrade to older major'
    $videoProtocol=Start-Process -FilePath $wrapper -ArgumentList '--test-intro-video' -Wait -PassThru
    Check ($videoProtocol.ExitCode -eq 0) 'intro journal restores exact files, partial interruption and Steam collision safe'

    $movies=Join-Path $game 'ChainedTogether/Content/Movies'
    New-Item -ItemType Directory -Force $movies|Out-Null
    $movie1=Join-Path $movies 'Lab42_ident_Palette_B.mp4';$movie2=Join-Path $movies 'SM_Ident_4K_2024_update.mp4'
    [IO.File]::WriteAllText($movie1,'original A');[IO.File]::WriteAllText($movie2,'original B')
    $hash1=Hash $movie1;$hash2=Hash $movie2
    $manifest=Join-Path $root 'steamapps/appmanifest_2567870.acf'
    [IO.File]::WriteAllLines($manifest,@('"AppState"','{',' "appid" "2567870"',' "installdir" "game"',' "StateFlags" "4"',' "buildid" "27499314"','}'))
    $fakeSource=@'
using System;
using System.IO;
public static class FakeChainedTogether {
 public static int Main(string[] args) {
   var root=AppDomain.CurrentDomain.BaseDirectory;
   File.WriteAllText(Path.Combine(root,"fixture-argv.txt"),String.Join("|",args));
   var m=Path.Combine(root,"ChainedTogether","Content","Movies");
   File.WriteAllText(Path.Combine(root,"fixture-movies.txt"),(File.Exists(Path.Combine(m,"Lab42_ident_Palette_B.mp4"))?"1":"0")+(File.Exists(Path.Combine(m,"SM_Ident_4K_2024_update.mp4"))?"1":"0"));
   System.Diagnostics.Process.Start(Path.Combine(root,"ChainedTogether","Binaries","Win64","ChainedTogether-Win64-Shipping.exe"));
   return 0;
 }
}
'@
    $fake=Join-Path $game 'ChainedTogether.exe'
    Add-Type -TypeDefinition $fakeSource -OutputAssembly $fake -OutputType ConsoleApplication
    $shippingFixture=Join-Path $win 'ChainedTogether-Win64-Shipping.exe'
    Remove-Item -LiteralPath $shippingFixture
    $shippingSource=@'
using System;
using System.IO;
public static class FakeShipping {
 public static int Main(){
   System.Threading.Thread.Sleep(1200);
   string root=Directory.GetParent(Directory.GetParent(Directory.GetParent(AppDomain.CurrentDomain.BaseDirectory.TrimEnd(Path.DirectorySeparatorChar)).FullName).FullName).FullName;
   string m=Path.Combine(root,"ChainedTogether","Content","Movies");
   File.WriteAllText(Path.Combine(root,"fixture-shipping-movies.txt"),(File.Exists(Path.Combine(m,"Lab42_ident_Palette_B.mp4"))?"1":"0")+(File.Exists(Path.Combine(m,"SM_Ident_4K_2024_update.mp4"))?"1":"0"));
   return 0;
 }
}
'@
    Add-Type -TypeDefinition $shippingSource -OutputAssembly $shippingFixture -OutputType ConsoleApplication
    # Simulate the chooser ONLY in this installed synthetic fixture, preserving
    # the production decision logic and running the real Steam wrapper.
    $actualScript=[IO.File]::ReadAllText($registered)
    $signature='function Show-Chooser([string]$Initial,[bool]$ModEnabled){'
    Check ($actualScript.Contains($signature)) 'fixture chooser target exists'
    $simulated=$actualScript.Replace($signature,($signature+" `n"+'  [IO.File]::WriteAllText((Join-Path $GameRoot "fixture-chooser.txt"),$Initial)'+ "`n"+'  return @{request=$Initial;remember=$false;enabled=$ModEnabled;channel=$UpdateChannel}'+"`n"))
    [IO.File]::WriteAllText($registered,$simulated,[Text.UTF8Encoding]::new($false))
    $p=Start-Process -FilePath $wrapper -ArgumentList ('"'+$fake+'" -dx12 "argument with spaces"') -Wait -PassThru
    Check ($p.ExitCode -eq 0) 'start wrapper returns successful game exit'
    Check (Test-Path (Join-Path $game 'fixture-chooser.txt')) 'old remembered preference still opens chooser'
    $channelMarker=Join-Path (Split-Path -Parent $registered) 'UpdateChannel.txt'
    Check ((Get-Content -Raw $channelMarker) -ceq 'Public') 'first launch defaults to Public'

    $introPreference=Join-Path $win 'WouffSkipIntro.txt'
    $argvMarker=Join-Path $game 'fixture-argv.txt'
    $movieMarker=Join-Path $game 'fixture-movies.txt'
    Check ((Get-Content -Raw $argvMarker) -ceq '-dx12|argument with spaces' -and (Get-Content -Raw $movieMarker) -ceq '00') 'default ON removes only startup movies while game is running; original args retained'
    Check ((Get-Content -Raw (Join-Path $game 'fixture-shipping-movies.txt')) -ceq '00') 'movies remain absent until real Shipping child exits after bootstrapper'
    Check ((Hash $movie1)-eq$hash1 -and (Hash $movie2)-eq$hash2) 'wrapper restored exact movies on game exit'
    Check (-not(Test-Path $introPreference)) 'default ON does not create or mutate an unrelated preference'
    $chooseOff=$actualScript.Replace($signature,($signature+"`n"+'  return @{request=$Initial;remember=$false;enabled=$ModEnabled;channel=$UpdateChannel;introChanged=$true;introValue=$false;introExpected="missing"}'+"`n"))
    [IO.File]::WriteAllText($registered,$chooseOff,[Text.UTF8Encoding]::new($false))
    $p=Start-Process -FilePath $wrapper -ArgumentList ('"'+$fake+'" -dx12 "argument with spaces"') -Wait -PassThru
    Check ($p.ExitCode -eq 0 -and (Get-Content -Raw $argvMarker) -ceq '-dx12|argument with spaces' -and (Get-Content -Raw $movieMarker) -ceq '11') 'explicit OFF preserves native game arguments'
    Check ((Get-Content -Raw $introPreference) -ceq '0') 'launcher explicit OFF saved to shared menu preference'
    $chooseOn=$actualScript.Replace($signature,($signature+"`n"+'  if((Read-StartupIntroPreference (Join-Path $Win64 "WouffSkipIntro.txt")).state -ne "off"){throw "intro read failed"};return @{request=$Initial;remember=$false;enabled=$ModEnabled;channel=$UpdateChannel;introChanged=$true;introValue=$true;introExpected="off"}'+"`n"))
    [IO.File]::WriteAllText($registered,$chooseOn,[Text.UTF8Encoding]::new($false))
    $p=Start-Process -FilePath $wrapper -ArgumentList ('"'+$fake+'" -dx12 -nostartupmovies') -Wait -PassThru
    Check ($p.ExitCode -eq 0 -and (Get-Content -Raw $argvMarker) -ceq '-dx12|-nostartupmovies') 'ON preserves user supplied args unchanged'
    Check ((Get-Content -Raw $introPreference) -ceq '1' -and (Get-Content -Raw $movieMarker) -ceq '00') 'launcher ON reads previous OFF, writes shared preference and skips logos'
    $chooseVanilla=$actualScript.Replace($signature,($signature+"`n"+'  return @{request="0 0 0";remember=$false;enabled=$false;channel=$UpdateChannel;introChanged=$true;introValue=$false;introExpected="on"}'+"`n"))
    [IO.File]::WriteAllText($registered,$chooseVanilla,[Text.UTF8Encoding]::new($false))
    $p=Start-Process -FilePath $wrapper -ArgumentList ('"'+$fake+'" -dx12') -Wait -PassThru
    Check ($p.ExitCode -eq 0 -and (Get-Content -Raw $introPreference) -ceq '1' -and (Get-Content -Raw $movieMarker) -ceq '11') 'Vanilla chooser retains shared ON preference but plays original intro'
    [IO.File]::WriteAllText($registered,$actualScript,[Text.UTF8Encoding]::new($false))
    & $registered -GameRoot $game -PrepareLaunch -UpdateChannel Dev -Selection '1 1 0'
    [IO.File]::WriteAllText($registered,$simulated,[Text.UTF8Encoding]::new($false))
    [IO.File]::WriteAllText($introPreference,'invalid')
    $p=Start-Process -FilePath $wrapper -ArgumentList ('"'+$fake+'" -dx12') -Wait -PassThru
    Check ($p.ExitCode -eq 0 -and (Get-Content -Raw $argvMarker) -ceq '-dx12') 'malformed preference fails closed without blocking launch'
    [IO.File]::WriteAllText($introPreference,'0')
    [IO.File]::WriteAllText($registered,$actualScript,[Text.UTF8Encoding]::new($false))
    & $registered -GameRoot $game -Selection '1 1 0' -SteamWrappedExe $fake -SteamWrappedArguments '-dx12'
    Check ((Get-Content -Raw $argvMarker) -ceq '-dx12') 'direct wrapper explicit OFF preserves native args'
    [IO.File]::WriteAllText($introPreference,'1')
    & $registered -GameRoot $game -Selection '1 1 0' -SteamWrappedExe $fake -SteamWrappedArguments '-dx12'
    Check ((Get-Content -Raw $argvMarker) -ceq '-dx12' -and (Get-Content -Raw $movieMarker) -ceq '00') 'direct wrapper ON moves only startup videos'
    Check ((Hash $movie1)-eq$hash1 -and (Hash $movie2)-eq$hash2) 'direct wrapper restores exact videos'
    & $registered -GameRoot $game -Selection '0 0 0' -DisableMod -SteamWrappedExe $fake -SteamWrappedArguments '-dx12'
    Check ((Get-Content -Raw $movieMarker) -ceq '11') 'Vanilla with default intro preference does not touch videos'
    # Explicit external JSON controls actual staged PAK/DLL selections and the
    # native movie behavior, not the observed runtime metadata.
    $jsonDir=Join-Path $win 'ReturnOfModding/Profiles';New-Item -ItemType Directory -Force $jsonDir|Out-Null
    $json=Join-Path $jsonDir 'startup.json'
    $settings=[ordered]@{schema_version=2;startup_profile='Default';active_profile='Default';bhop_patch='unknown';next_launch=[ordered]@{mod_enabled=$true;race_enabled=$true;bhop_patch='claude';skip_game_intro=$false;update_channel='Public'}}
    [IO.File]::WriteAllText($json,($settings|ConvertTo-Json -Depth 10))
    & $registered -GameRoot $game -StageOnly -UseJson
    Check ((Test-Path $dll) -and -not(Test-Path (Join-Path $paks 'Wouff_race_P.pak')) -and (Test-Path (Join-Path $paks 'Wouff_jnkprod_P.pak')) -and -not(Test-Path (Join-Path $paks 'Wouff_gpt_P.pak'))) 'Public JSON blocks Race while preserving Claude and DLL'
    Check (-not (Get-Content -Raw $json|ConvertFrom-Json).next_launch.race_enabled) 'Public JSON reflects effective Race off'
    $settings.next_launch.update_channel='Dev'
    [IO.File]::WriteAllText($json,($settings|ConvertTo-Json -Depth 10))
    & $registered -GameRoot $game -StageOnly -UseJson
    Check ((Test-Path (Join-Path $paks 'Wouff_race_P.pak')) -and (Test-Path (Join-Path $paks 'Wouff_jnkprod_P.pak'))) 'Dev JSON permits Race'
    $settings.next_launch.update_channel='Public'
    [IO.File]::WriteAllText($json,($settings|ConvertTo-Json -Depth 10))
    & $registered -GameRoot $game -StageOnly -UseJson
    Check (-not(Test-Path (Join-Path $paks 'Wouff_race_P.pak')) -and (Test-Path (Join-Path $paks 'Wouff_jnkprod_P.pak'))) 'Dev-to-Public removes only Race, retains B-Hop'
    Check ((Get-Content -Raw $introPreference) -ceq '0') 'JSON false is applied to shared intro preference'
    $observed=Get-Content -Raw $json|ConvertFrom-Json
    Check ($observed.bhop_patch -ceq 'unknown' -and $observed.active_profile -ceq 'Default' -and $observed.next_launch.bhop_patch -ceq 'claude') 'requested patch remains separate from observed data'
    $beforeInvalid=Hash $prefPath;$settings.next_launch.skip_game_intro='true'
    [IO.File]::WriteAllText($json,($settings|ConvertTo-Json -Depth 10))
    $failed=$false;try{& $registered -GameRoot $game -StageOnly -UseJson}catch{$failed=$true}
    Check ($failed -and (Hash $prefPath) -eq $beforeInvalid -and (Get-Content -Raw $introPreference) -ceq '0') 'wrong JSON type rejected before staging'
    $settings.next_launch.skip_game_intro=$true;$settings.next_launch.bhop_patch='gpt';$settings.next_launch.race_enabled=$false
    [IO.File]::WriteAllText($json,($settings|ConvertTo-Json -Depth 10))
    $p=Start-Process -FilePath $wrapper -ArgumentList ('--launch-configured "'+$fake+'" -dx12') -Wait -PassThru
    Check ($p.ExitCode -eq 0 -and (Get-Content -Raw $movieMarker) -ceq '00' -and (Hash $movie1) -eq $hash1 -and (Hash $movie2) -eq $hash2) 'configured wrapper skips logos and restores originals without chooser'
    Check ((Test-Path (Join-Path $paks 'Wouff_gpt_P.pak')) -and -not(Test-Path (Join-Path $paks 'Wouff_race_P.pak'))) 'configured wrapper reads changed JSON on next launch'
    $settings.next_launch.skip_game_intro=$false;$settings.next_launch.bhop_patch='vanilla';$settings.next_launch.mod_enabled=$false
    [IO.File]::WriteAllText($json,($settings|ConvertTo-Json -Depth 10))
    $p=Start-Process -FilePath $wrapper -ArgumentList ('--launch-configured "'+$fake+'" -dx12') -Wait -PassThru
    Check ($p.ExitCode -eq 0 -and (Get-Content -Raw $movieMarker) -ceq '11' -and -not(Test-Path $dll) -and @(Get-ChildItem $paks -Filter '*_P.pak' -File).Count -eq 0) 'configured wrapper applies complete Vanilla and original logos'
    Remove-Item -LiteralPath $json
    & $registered -GameRoot $game -PrepareLaunch -UpdateChannel Dev -Selection '1 1 0'
    [IO.File]::WriteAllText($introPreference,'0')
    Remove-Item $argvMarker,(Join-Path $game 'fixture-chooser.txt')
    $cancelled=$actualScript.Replace($signature,($signature+"`n"+'  [IO.File]::WriteAllText((Join-Path $GameRoot "fixture-chooser.txt"),$Initial)'+"`n"+'  return $null'+"`n"))
    [IO.File]::WriteAllText($registered,$cancelled,[Text.UTF8Encoding]::new($false))
    $pending=Join-Path $game 'ChainedTogether/Content/WouffIntroVideoSession-v1'
    New-Item -ItemType Directory $pending|Out-Null
    [IO.File]::WriteAllLines((Join-Path $pending 'state.txt'),@('WOUFF_INTRO_VIDEO_SESSION_V1',$hash1,$hash2))
    [IO.File]::Move($movie1,(Join-Path $pending ([IO.Path]::GetFileName($movie1))))
    $p=Start-Process -FilePath $wrapper -ArgumentList ('"'+$fake+'" -dx12') -Wait -PassThru
    Check ($p.ExitCode -eq 0 -and (Test-Path (Join-Path $game 'fixture-chooser.txt'))) 'every next launch opens chooser'
    Check (-not(Test-Path (Join-Path $game 'fixture-argv.txt'))) 'cancelled chooser never launches game'
    Check ((Get-Content -Raw $introPreference) -ceq '0') 'cancel keeps shared OFF preference'
    Check ((Hash $movie1)-eq$hash1 -and (Hash $movie2)-eq$hash2 -and -not(Test-Path $pending)) 'previous interrupted intro restored before cancelled chooser'
    # The update protocol fixture intentionally uses an unavailable build.
    Remove-Item -LiteralPath $manifest
    # Simulated real Check for updates button: preserve transient choices, never start game.
    $beforeCheck=Hash $prefPath
    $checkBody=@'
  $flag=Join-Path $GameRoot "fixture-update-check.txt"
  if(-not(Test-Path $flag)){
    [IO.File]::WriteAllText($flag,"clicked")
    return @{request="1 2 0";remember=$false;enabled=$false;update=$true;channel="Dev";introChanged=$true;introValue=$true;introExpected="off"}
  }
  [IO.File]::WriteAllText($flag,("$Initial|$ModEnabled|$UpdateChannel|$UpdateStatus|$DraftChoice"))
  return $null
'@
    $checked=$actualScript.Replace($signature,($signature+" `n"+$checkBody+"`n"))
    [IO.File]::WriteAllText($registered,$checked,[Text.UTF8Encoding]::new($false))
    $p=Start-Process -FilePath $wrapper -ArgumentList ('"'+$fake+'" -dx12') -Wait -PassThru
    Check ($p.ExitCode -eq 0) 'manual update check returns to chooser'
    $checkResult=Get-Content -Raw (Join-Path $game 'fixture-update-check.txt')
    Check ($checkResult -like '1 2 0|False|Dev|Could not read the installed Steam game build*') 'manual check preserves draft choices and gives explicit unavailable-build status'
    Check ((Hash $prefPath) -eq $beforeCheck -and -not(Test-Path (Join-Path $game 'fixture-argv.txt'))) 'check does not stage a profile or start the game'
    Check ($checkResult.EndsWith('|1 2 0 0 1') -and (Get-Content -Raw $introPreference) -ceq '0') 'update check preserves intro draft without writing and Mod Off remains Off'
    Check ((Get-Content -Raw $channelMarker) -ceq 'Dev') 'explicit Dev selection is persisted across chooser reopen'
    [IO.File]::WriteAllText($registered,$actualScript,[Text.UTF8Encoding]::new($false))
    & $registered -GameRoot $game -StageOnly -UpdateChannel Dev -Selection '1 1 0' -DisableMod -RememberChoice
    Check (-not(Test-Path $dll)) 'Mod Off removes the active DLL'
    Check ((Hash $disabled) -ceq $dllHash) 'Mod Off preserves exact DLL bytes'
    Check (@(Get-ChildItem $paks -Filter '*_P.pak' -File).Count -eq 2) 'DLL Off retains selected standalone Race and B-Hop PAKs'
    $pref=Get-Content -Raw (Join-Path $win 'WouffLauncherSettings.json')|ConvertFrom-Json
    Check ($pref.version -eq 2 -and -not $pref.enabled -and -not $pref.remember -and $pref.request -eq '1 1 0') 'DLL Off preserves independent PAK selections and requires chooser next launch'
    & $registered -GameRoot $game -PrepareLaunch -UpdateChannel Dev -Selection '1 1 0' -DisableMod
    Check ((-not(Test-Path $dll)) -and (@(Get-ChildItem $paks -Filter '*_P.pak' -File).Count -eq 2)) 'launcher PrepareLaunch allows both PAKs without DLL'
    & $registered -GameRoot $game -StageOnly -UpdateChannel Dev -Selection '1 0 0' -DisableMod
    Check ((-not(Test-Path $dll)) -and (@(Get-ChildItem $paks -Filter '*_P.pak' -File).Count -eq 1)) 'Race standalone only'
    & $registered -GameRoot $game -StageOnly -Selection '0 1 0' -DisableMod
    Check ((-not(Test-Path $dll)) -and (@(Get-ChildItem $paks -Filter '*_P.pak' -File).Count -eq 1)) 'B-Hop standalone only'
    & $registered -GameRoot $game -PrepareLaunch -Selection '0 0 0' -DisableMod
    Check ((-not(Test-Path $dll)) -and (@(Get-ChildItem $paks -Filter '*_P.pak' -File).Count -eq 0)) 'all off preset stages truly vanilla'
    Check ((Get-Content -Raw $introPreference) -ceq '0') 'switching DLL and PAK presets does not reset Skip intro OFF'
    & $registered -GameRoot $game -StageOnly -UpdateChannel Dev -Selection '1 1 0' -ManageMod -RememberChoice
    Check ((Hash $dll) -ceq $dllHash -and -not(Test-Path $disabled)) 'Mod On restores exact DLL'
    Check (@(Get-ChildItem $paks -Filter '*_P.pak' -File).Count -eq 2) 'Mod On restores selected PAKs'
    & $registered -GameRoot $game -StageOnly -UpdateChannel Dev -Selection $presetClaude.request -ManageMod -RememberChoice
    Check (@(Get-ChildItem $paks -File).Count -eq 2) 'Full Claude stages exactly two active PAKs'
    Check ((Hash $dll) -ceq $dllHash -and (Test-Path (Join-Path $paks 'Wouff_race_P.pak')) -and (Test-Path (Join-Path $paks 'Wouff_jnkprod_P.pak')) -and -not(Test-Path (Join-Path $paks 'Wouff_gpt_P.pak'))) 'Full Claude stages DLL and exactly Race plus Claude'
    Check (((Hash (Join-Path $paks 'Wouff_race_P.pak')) -eq (Hash (Join-Path $profiles 'ChainedTogether-Race-1to4-GPT_P.pak'))) -and ((Hash (Join-Path $paks 'Wouff_jnkprod_P.pak')) -eq (Hash (Join-Path $profiles 'JnkProd-BHop_P.pak')))) 'Full Claude exact payload hashes'
    & $registered -GameRoot $game -StageOnly -UpdateChannel Dev -Selection $presetGpt.request -ManageMod -RememberChoice
    Check (@(Get-ChildItem $paks -File).Count -eq 2) 'Full GPT stages exactly two active PAKs'
    Check ((Hash $dll) -ceq $dllHash -and (Test-Path (Join-Path $paks 'Wouff_race_P.pak')) -and (Test-Path (Join-Path $paks 'Wouff_gpt_P.pak')) -and -not(Test-Path (Join-Path $paks 'Wouff_jnkprod_P.pak'))) 'Full GPT stages DLL and exactly Race plus GPT'
    Check (((Hash (Join-Path $paks 'Wouff_race_P.pak')) -eq (Hash (Join-Path $profiles 'ChainedTogether-Race-1to4-GPT_P.pak'))) -and ((Hash (Join-Path $paks 'Wouff_gpt_P.pak')) -eq (Hash (Join-Path $profiles 'ChainedTogether-BHop-Strict-Revert-GPT-v03_P.pak')))) 'Full GPT exact payload hashes'
    $conflict=Join-Path $paks 'UnknownRace_P.pak';[IO.File]::WriteAllText($conflict,'unknown asset')
    $failed=$false;try{& $registered -GameRoot $game -StageOnly -Selection '0 0 0' -DisableMod}catch{$failed=$true}
    Check ($failed -and (Hash $dll) -ceq $dllHash -and -not(Test-Path $disabled)) 'conflicting PAK failure rolls back DLL switch'
    Remove-Item -LiteralPath $conflict
    [IO.File]::WriteAllText($dll,'unrelated proxy')
    $failed=$false;try{& $registered -GameRoot $game -StageOnly -Selection '0 0 0' -DisableMod}catch{$failed=$true}
    Check ($failed -and (Get-Content -Raw $dll) -ceq 'unrelated proxy') 'unknown proxy is not moved'
    # Migrate from a known synthetic v3 install without replacing unknown files.
    $legacyKit=Join-Path $root 'legacy-kit';$legacyProfiles=Join-Path $legacyKit 'PakProfiles'
    $legacySrc=Join-Path $PSScriptRoot '../next/overlay/profile/v3'
    New-Item -ItemType Directory -Force $legacyProfiles|Out-Null
    Copy-Item (Join-Path $legacySrc 'Start-Wouff-Profile.ps1'),(Join-Path $legacySrc 'Apply-Wouff-Profile.ps1'),(Join-Path $legacySrc 'Start-Wouff-Profile.bat') $legacyKit
    foreach($pair in $files){
      Copy-Item (Join-Path $profiles $pair[0]) (Join-Path $legacyProfiles $pair[0])
      foreach($name in @('Start-Wouff-Profile.ps1','Apply-Wouff-Profile.ps1')){
        $path=Join-Path $legacyKit $name
        [IO.File]::WriteAllText($path,[IO.File]::ReadAllText($path).Replace($pair[1],(Hash (Join-Path $legacyProfiles $pair[0]))),[Text.UTF8Encoding]::new($false))
      }
    }
    $migrationGame=Join-Path $root 'migration-game';$migrationWin=Join-Path $migrationGame 'ChainedTogether/Binaries/Win64';$migrationPaks=Join-Path $migrationGame 'ChainedTogether/Content/Paks'
    New-Item -ItemType Directory -Force $migrationWin,$migrationPaks|Out-Null
    New-Item -ItemType File -Path (Join-Path $migrationWin 'ChainedTogether-Win64-Shipping.exe')|Out-Null
    & (Join-Path $legacyKit 'Start-Wouff-Profile.ps1') -GameRoot $migrationGame -InstallOnly
    $newMigrationKit=Join-Path $root 'migration-kit';Copy-Item $kit $newMigrationKit -Recurse
    $newMigrationStart=Join-Path $newMigrationKit 'Start-Wouff-Profile.ps1'
    $migrationText=[IO.File]::ReadAllText($newMigrationStart).Replace('68e73d3cec750af26ca7d74fa4619c3021a9081050d94e07129b423054362cf4',(Hash (Join-Path $legacyKit 'Start-Wouff-Profile.ps1'))).Replace('90542f424dbad23d58ab880ed718f2270a2ac0a9303eeec248e2713941f1a157',(Hash (Join-Path $legacyKit 'Apply-Wouff-Profile.ps1')))
    [IO.File]::WriteAllText($newMigrationStart,$migrationText,[Text.UTF8Encoding]::new($false))
    & $newMigrationStart -GameRoot $migrationGame -InstallOnly
    $migrated=Join-Path $migrationWin 'WouffProfileLauncher/v3'
    Check ((Hash (Join-Path $migrated 'Start-Wouff-Profile.ps1')) -eq (Hash $newMigrationStart)) 'known v3 files migrate to new launcher'
    Check (@(Get-ChildItem $migrated -Filter '*.preupgrade.*.bak' -File).Count -eq 2) 'legacy scripts backed up on migration'
    & (Join-Path $migrated 'Start-Wouff-Profile.ps1') -GameRoot $migrationGame -StageOnly -Selection '0 1 1' -RememberChoice
    Check (@(Get-ChildItem $migrationPaks -Filter '*_P.pak' -File).Count -eq 1) 'migrated launcher drops legacy Unchained choice'
    # Test the full file install entry on a separate fake game path.
    $setupGame=Join-Path $root 'setup-game'
    $setupWin=Join-Path $setupGame 'ChainedTogether/Binaries/Win64';$setupPaks=Join-Path $setupGame 'ChainedTogether/Content/Paks'
    New-Item -ItemType Directory -Force $setupWin,$setupPaks|Out-Null
    New-Item -ItemType File -Path (Join-Path $setupWin 'ChainedTogether-Win64-Shipping.exe')|Out-Null
    Copy-Item $wrapperSource (Join-Path $kit 'SteamProfileLauncher.cs')
    $installerSrc=Join-Path $PSScriptRoot '../next/overlay/installer/v4/Install-Wouff-Together.ps1'
    $installer=Join-Path $kit 'Install-Wouff-Together.ps1'
    $scriptText=[IO.File]::ReadAllText($installerSrc)
    foreach($name in @('Start-Wouff-Profile.ps1','Apply-Wouff-Profile.ps1')){
      $scriptText=$scriptText.Replace((Hash (Join-Path $source $name)),(Hash (Join-Path $kit $name)))
    }
    [IO.File]::WriteAllText($installer,$scriptText,[Text.UTF8Encoding]::new($false))
    $candidate=Join-Path $root 'candidate.dll';[IO.File]::WriteAllText($candidate,'fixture DLL bytes only')
    & powershell.exe -NoProfile -File $installer -GameRoot $setupGame -CandidateDll $candidate -ExpectedDllSha256 (Hash $candidate)
    Check ($LASTEXITCODE -eq 0) 'installer subprocess succeeds'
    Check ((Hash (Join-Path $setupWin 'd3d12.dll')) -ceq (Hash $candidate)) 'installer stages exact DLL'
    Check (Test-Path (Join-Path $setupWin 'WouffProfileLauncher/v3/WouffSteamLauncher.exe')) 'installer creates stable Steam wrapper'
    & powershell.exe -NoProfile -File $installer -GameRoot $setupGame -CandidateDll $candidate -ExpectedDllSha256 (Hash $candidate)
    Check ($LASTEXITCODE -eq 0) 'installer subprocess succeeds'
    Check ((Hash (Join-Path $setupWin 'd3d12.dll')) -ceq (Hash $candidate)) 'installer update is idempotent'
    # Synthetic previous public registration with a valid binary marker.
    # Refuse a modified wrapper even when its source marker is known.
    $wrapperDir=Join-Path $setupWin 'WouffProfileLauncher/v3'
    $sourceMarker=Join-Path $wrapperDir 'WouffSteamLauncher.source.sha256'
    $binaryMarker=Join-Path $wrapperDir 'WouffSteamLauncher.binary.sha256'
    $installedWrapper=Join-Path $wrapperDir 'WouffSteamLauncher.exe'
    $priorSource='9b87d315564028b405fdb15856434c6f5ae0c8916fd6f8629b51643d507736f3'
    [IO.File]::WriteAllText($sourceMarker,$priorSource)
    [IO.File]::WriteAllText($binaryMarker,('0'*64))
    & powershell.exe -NoProfile -File $installer -GameRoot $setupGame -CandidateDll $candidate -ExpectedDllSha256 (Hash $candidate)
    Check ($LASTEXITCODE -ne 0 -and (Get-Content -Raw $sourceMarker).Trim() -eq $priorSource) 'modified previous public launcher refused'
    [IO.File]::WriteAllText($binaryMarker,(Hash $installedWrapper))
    & powershell.exe -NoProfile -File $installer -GameRoot $setupGame -CandidateDll $candidate -ExpectedDllSha256 (Hash $candidate)
    Check ($LASTEXITCODE -eq 0 -and (Get-Content -Raw $sourceMarker).Trim() -eq (Hash $wrapperSource)) 'known Beta 36-53 registration upgrades to semantic launcher'
    Check ((Get-Content -Raw $binaryMarker).Trim() -eq (Hash $installedWrapper)) 'upgraded launcher binary marker verified'
    # The immediately previous public launcher must also upgrade with its verified marker.
    $beta15Source='a1ae3e75a4ac918d964bb93b965171f2b8d1deebf5d168c3511fa81339d684de'
    [IO.File]::WriteAllText($sourceMarker,$beta15Source)
    [IO.File]::WriteAllText($binaryMarker,('0'*64))
    & powershell.exe -NoProfile -File $installer -GameRoot $setupGame -CandidateDll $candidate -ExpectedDllSha256 (Hash $candidate)
    Check ($LASTEXITCODE -ne 0 -and (Get-Content -Raw $sourceMarker).Trim() -eq $beta15Source) 'modified beta.15 launcher refused'
    [IO.File]::WriteAllText($binaryMarker,(Hash $installedWrapper))
    & powershell.exe -NoProfile -File $installer -GameRoot $setupGame -CandidateDll $candidate -ExpectedDllSha256 (Hash $candidate)
    Check ($LASTEXITCODE -eq 0 -and (Get-Content -Raw $sourceMarker).Trim() -eq (Hash $wrapperSource)) 'beta.15 launcher upgrades to update summaries'
    # The current pre-channel launcher is a known migration source, and
    # updating files must not reset an explicitly selected release channel.
    $preChannelSource='b09b2911e723310f6f3c81b23054d79ea41e5bb3c0514a04197822efb1d9dae9'
    $savedChannel=Join-Path $wrapperDir 'UpdateChannel.txt'
    [IO.File]::WriteAllText($savedChannel,'Dev')
    [IO.File]::WriteAllText($sourceMarker,$preChannelSource)
    [IO.File]::WriteAllText($binaryMarker,('0'*64))
    & powershell.exe -NoProfile -File $installer -GameRoot $setupGame -CandidateDll $candidate -ExpectedDllSha256 (Hash $candidate)
    Check ($LASTEXITCODE -ne 0 -and (Get-Content -Raw $sourceMarker).Trim() -eq $preChannelSource) 'modified pre-channel launcher refused'
    [IO.File]::WriteAllText($binaryMarker,(Hash $installedWrapper))
    & powershell.exe -NoProfile -File $installer -GameRoot $setupGame -CandidateDll $candidate -ExpectedDllSha256 (Hash $candidate)
    Check ($LASTEXITCODE -eq 0 -and (Get-Content -Raw $sourceMarker).Trim() -eq (Hash $wrapperSource)) 'pre-channel launcher upgraded'
    Check ((Get-Content -Raw $savedChannel) -ceq 'Dev') 'installer preserves selected Dev channel'
    # Beta.19 uses a different, known wrapper source. Upgrade only if its
    # installed binary is intact, and do not reset the explicit intro choice.
    $beta19Source='ca695aed343f6a56da657b073db9e84d2d1c0410f5886f3b58905e62e9163b6f'
    $setupIntroPreference=Join-Path $setupWin 'WouffSkipIntro.txt'
    [IO.File]::WriteAllText($setupIntroPreference,'0')
    [IO.File]::WriteAllText($sourceMarker,$beta19Source)
    [IO.File]::WriteAllText($binaryMarker,('0'*64))
    & powershell.exe -NoProfile -File $installer -GameRoot $setupGame -CandidateDll $candidate -ExpectedDllSha256 (Hash $candidate)
    Check ($LASTEXITCODE -ne 0 -and (Get-Content -Raw $sourceMarker).Trim() -eq $beta19Source) 'modified beta.19 launcher refused'
    [IO.File]::WriteAllText($binaryMarker,(Hash $installedWrapper))
    & powershell.exe -NoProfile -File $installer -GameRoot $setupGame -CandidateDll $candidate -ExpectedDllSha256 (Hash $candidate)
    Check ($LASTEXITCODE -eq 0 -and (Get-Content -Raw $sourceMarker).Trim() -eq (Hash $wrapperSource)) 'beta.19 launcher upgrades to startup intro preference'
    Check ((Get-Content -Raw $setupIntroPreference) -ceq '0') 'installer preserves explicit OFF preference'
    $beta20Source='5329854b0c1ed982355f7ae749b3c2efa384918d83410c3a6833379ae83e79a1'
    [IO.File]::WriteAllText($sourceMarker,$beta20Source)
    [IO.File]::WriteAllText($binaryMarker,('0'*64))
    & powershell.exe -NoProfile -File $installer -GameRoot $setupGame -CandidateDll $candidate -ExpectedDllSha256 (Hash $candidate)
    Check ($LASTEXITCODE -ne 0 -and (Get-Content -Raw $sourceMarker).Trim() -eq $beta20Source) 'modified beta.20 launcher refused'
    [IO.File]::WriteAllText($binaryMarker,(Hash $installedWrapper))
    & powershell.exe -NoProfile -File $installer -GameRoot $setupGame -CandidateDll $candidate -ExpectedDllSha256 (Hash $candidate)
    Check ($LASTEXITCODE -eq 0 -and (Get-Content -Raw $sourceMarker).Trim() -eq (Hash $wrapperSource)) 'beta.20 launcher upgrades and preserves explicit OFF'
    Check ((Get-Content -Raw $setupIntroPreference) -ceq '0') 'beta.20 OFF retained'
    # Partial/manual uninstall: all dedicated files are preflighted before
    # consent. A declined repair cannot overwrite or remove any old files.
    $wrapperBefore=Hash $installedWrapper
    Remove-Item -LiteralPath $sourceMarker,$binaryMarker
    $installedStart=Join-Path $wrapperDir 'Start-Wouff-Profile.ps1'
    Add-Content -LiteralPath $installedStart -Value '# local edit'
    $startBefore=Hash $installedStart
    $registration=Join-Path $wrapperDir 'SteamRegistration-123.bin'
    [IO.File]::WriteAllText($registration,'fixture registration')
    & powershell.exe -NoProfile -File $installer -GameRoot $setupGame -CandidateDll $candidate -ExpectedDllSha256 (Hash $candidate)
    Check ($LASTEXITCODE -eq 2 -and (Hash $installedWrapper) -eq $wrapperBefore -and (Hash $installedStart) -eq $startBefore) 'unverified launcher and edited support refused without consent'
    & powershell.exe -NoProfile -File $installer -GameRoot $setupGame -CandidateDll $candidate -ExpectedDllSha256 (Hash $candidate) -BackupLauncher
    Check ($LASTEXITCODE -eq 0) 'consented whole launcher repair succeeds'
    $backups=@(Get-ChildItem (Split-Path -Parent $wrapperDir) -Directory -Filter 'v3-before-reinstall-*')
    Check ($backups.Count -eq 1 -and (Hash (Join-Path $backups[0].FullName 'WouffSteamLauncher.exe')) -eq $wrapperBefore -and (Hash (Join-Path $backups[0].FullName 'Start-Wouff-Profile.ps1')) -eq $startBefore) 'old wrapper and edited support retained byte-for-byte'
    Check ((Get-Content -Raw $savedChannel) -ceq 'Dev' -and (Get-Content -Raw $setupIntroPreference) -ceq '0' -and (Get-Content -Raw $registration) -ceq 'fixture registration') 'repair retains channel, intro preference and registration'
    Check ((Hash $installedWrapper) -eq (Get-Content -Raw $binaryMarker).Trim() -and (Hash $installedStart) -eq (Hash (Join-Path $kit 'Start-Wouff-Profile.ps1'))) 'repaired launcher support and markers verified'
    # Missing support file also requires one repair, preserving untouched files.
    Remove-Item -LiteralPath (Join-Path $wrapperDir 'Apply-Wouff-Profile.ps1')
    & powershell.exe -NoProfile -File $installer -GameRoot $setupGame -CandidateDll $candidate -ExpectedDllSha256 (Hash $candidate) -BackupLauncher
    Check ($LASTEXITCODE -eq 0 -and (Test-Path (Join-Path $wrapperDir 'Apply-Wouff-Profile.ps1'))) 'partial support install recovered'
    # Failure after moving original v3 restores it before returning.
    $approvedPak=Join-Path $kit 'PakProfiles/ChainedTogether-Race-1to4-GPT_P.pak'
    $savedPak=[IO.File]::ReadAllBytes($approvedPak)
    $wrapperBefore=Hash $installedWrapper
    $installedStartBefore=Hash $installedStart
    try{
      [IO.File]::WriteAllBytes($approvedPak,[byte[]]@(1,2,3,4))
      & powershell.exe -NoProfile -File $installer -GameRoot $setupGame -CandidateDll $candidate -ExpectedDllSha256 (Hash $candidate) -BackupLauncher
      Check ($LASTEXITCODE -ne 0 -and (Hash $installedWrapper) -eq $wrapperBefore -and (Hash $installedStart) -eq $installedStartBefore) 'failed repair restores original launcher folder'
    }finally{[IO.File]::WriteAllBytes($approvedPak,$savedPak)}
    # Unknown binary cannot be overwritten without explicit backup consent.
    $originalWrapper=[IO.File]::ReadAllBytes($installedWrapper)
    [IO.File]::WriteAllBytes($installedWrapper,[byte[]]@(7,6,5,4))
    $unknownHash=Hash $installedWrapper
    & powershell.exe -NoProfile -File $installer -GameRoot $setupGame -CandidateDll $candidate -ExpectedDllSha256 (Hash $candidate)
    Check ($LASTEXITCODE -eq 2 -and (Hash $installedWrapper) -eq $unknownHash) 'unknown/custom executable refused and preserved without consent'
    [IO.File]::WriteAllBytes($installedWrapper,$originalWrapper)
    $accountTest=Start-Process -FilePath (Resolve-Path 'dist/WouffSetupStub.exe') -ArgumentList '--test-account-selection' -Wait -PassThru
    Check ($accountTest.ExitCode -eq 0) 'unique previous registration reused; ambiguous and foreign records refused'
    Write-Host "PROFILE_V4_FIXTURE_PASS $checks checks"
    $global:LASTEXITCODE=0 # expected refusal/rollback subprocesses were asserted above
} finally {if(Test-Path $root){Remove-Item -LiteralPath $root -Recurse -Force}}


