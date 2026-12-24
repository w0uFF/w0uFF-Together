$ErrorActionPreference='Stop'
$root=Join-Path ([IO.Path]::GetTempPath()) ('wouff-profile-v3-fixture-'+[guid]::NewGuid().ToString('N'))
$kit=Join-Path $root 'kit';$profiles=Join-Path $kit 'PakProfiles';$game=Join-Path $root 'game'
$win=Join-Path $game 'ChainedTogether/Binaries/Win64';$paks=Join-Path $game 'ChainedTogether/Content/Paks'
$source=Join-Path $PSScriptRoot '../next/overlay/profile/v3'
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
    foreach($case in @(@('1 1 0','Wouff_race_P.pak','Wouff_gpt_P.pak'),@('1 2 0','Wouff_race_P.pak','Wouff_jnkprod_P.pak'),@('0 0 0'),@('0 1 1','Wouff_gpt_P.pak','Wouff_unchained_P.pak'))){
      & $registered -GameRoot $game -StageOnly -Selection $case[0] -RememberChoice
      $actual=@(Get-ChildItem $paks -File|ForEach-Object Name|Sort-Object)
      $expected=@($case|Select-Object -Skip 1|Sort-Object)
      Check (($actual -join '|') -ceq ($expected -join '|')) "selection $($case[0]) stages exact desired PAKs"
      Check ((Get-Content -Raw (Join-Path $win 'WouffNextProfile.txt')).Trim() -ceq $case[0]) 'request matches applied selection'
    }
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
    Check ((Get-Content -Raw (Join-Path $win 'WouffNextProfile.txt')).Trim() -ceq '0 1 1') 'failed apply preserves the previous request'
    # Restore the known fixture, then exercise the actual start wrapper and
    # remembered choice with a fake game executable (never the installed game).
    Copy-Item (Join-Path $profiles 'JnkProd-BHop_P.pak') $asset -Force
    $flag=Join-Path $win 'WouffShowProfileChooser.txt'
    [IO.File]::WriteAllText($flag,'1')
    & $registered -GameRoot $game -StageOnly -Selection '0 1 1' -RememberChoice
    Check (Test-Path $flag) 'explicit restart preserves requested next-launch chooser'
    Remove-Item -LiteralPath $flag
    $wrapperSource=Join-Path $source 'SteamProfileLauncher.cs'
    $wrapper=Join-Path $win 'WouffProfileLauncher/v3/WouffSteamLauncher.exe'
    Add-Type -Path $wrapperSource -OutputAssembly $wrapper -OutputType WindowsApplication -ReferencedAssemblies 'System.dll','System.Windows.Forms.dll'
    Check (Test-Path $wrapper -PathType Leaf) 'Steam wrapper compiles'
    $fakeSource=@'
using System;
using System.IO;
public static class FakeChainedTogether {
 public static int Main(string[] args) {
   File.WriteAllText(Path.Combine(AppDomain.CurrentDomain.BaseDirectory,"fixture-argv.txt"),String.Join("|",args));
   return 0;
 }
}
'@
    $fake=Join-Path $game 'ChainedTogether.exe'
    Add-Type -TypeDefinition $fakeSource -OutputAssembly $fake -OutputType ConsoleApplication
    $p=Start-Process -FilePath $wrapper -ArgumentList ('"'+$fake+'" -dx12 "argument with spaces"') -Wait -PassThru
    Check ($p.ExitCode -eq 0) 'remembered start wrapper returns successful game exit'
    Check ((Get-Content -Raw (Join-Path $game 'fixture-argv.txt')) -ceq '-dx12|argument with spaces') 'wrapper forwards original game arguments'
    Write-Host "PROFILE_V3_FIXTURE_PASS $checks checks"
} finally {if(Test-Path $root){Remove-Item -LiteralPath $root -Recurse -Force}}
