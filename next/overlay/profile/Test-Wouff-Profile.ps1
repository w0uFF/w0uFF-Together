$ErrorActionPreference='Stop'
$root=Join-Path ([IO.Path]::GetTempPath()) ('WouffProfileTest-'+[guid]::NewGuid().ToString('N'))
$game=Join-Path $root 'game'
$win=Join-Path $game 'ChainedTogether/Binaries/Win64'
$paks=Join-Path $game 'ChainedTogether/Content/Paks'
$script=Join-Path $root 'profile'
$store=Join-Path $script 'PakProfiles'
New-Item -ItemType Directory -Force $win,$paks,$store|Out-Null
New-Item -ItemType File -Path (Join-Path $win 'ChainedTogether-Win64-Shipping.exe')|Out-Null
Copy-Item (Join-Path $PSScriptRoot 'Start-Wouff-Profile.ps1') (Join-Path $script 'Start-Wouff-Profile.ps1')
Copy-Item (Join-Path $PSScriptRoot 'Start-Wouff-Profile.bat') (Join-Path $script 'Start-Wouff-Profile.bat')
$apply=Get-Content -Raw -LiteralPath (Join-Path $PSScriptRoot 'Apply-Wouff-Profile.ps1')
$fixtures=@{
 'ChainedTogether-Race-1to4-GPT_P.pak'='db6d7a2294ecd401c8eae050cb82ef7773ff2db93d7b014a6397e93aa2776aee'
 'ChainedTogether-BHop-Strict-Revert-GPT-v03_P.pak'='519db5c0eae456cf19394952fdce19d7b55a28163bcb8dfa8c9073a283428cd8'
 'JnkProd-BHop_P.pak'='159ab82369962dbcb379bc5e7e2d83b407d473d1efbf32102ecc9bd4bc04767a'
 'ChainedTogether-Unchained-Private-Practice_P.pak'='4257bacebf9bb3e6a7b4869476c122901d038b472bbb2bf20e6f1083497eb113'
}
# Only test fixture manifest hashes are replaced in an isolated copy. No real PAKs or game files.
foreach($name in $fixtures.Keys){
  $file=Join-Path $store $name
  [IO.File]::WriteAllText($file,"synthetic fixture $name")
  $stream=[IO.File]::OpenRead($file);$sha=[Security.Cryptography.SHA256]::Create();try{$digest=([BitConverter]::ToString($sha.ComputeHash($stream))).Replace('-','').ToLowerInvariant()}finally{$sha.Dispose();$stream.Dispose()}
  $apply=$apply.Replace($fixtures[$name],$digest)
}
[IO.File]::WriteAllText((Join-Path $script 'Apply-Wouff-Profile.ps1'),$apply)
$start=Join-Path $script 'Start-Wouff-Profile.ps1'
$req=Join-Path $win 'WouffNextProfile.txt'
$settings=Join-Path $win 'WouffLauncherSettings.json'
$managed=Join-Path $win 'WouffManagedPaks.json'
$checks=0
function Check([bool]$Condition,[string]$Label){if(-not $Condition){throw "FAIL $Label"};$script:checks++;Write-Host "PASS $Label"}
try{
  & $start -GameRoot $game -StageOnly -Selection '0 0 0' -RememberChoice
  Check ((Get-Content -Raw -LiteralPath $settings|ConvertFrom-Json).remember -eq $true) 'Vanilla choice remembered'
  $before=@(Get-ChildItem -LiteralPath $win -Filter 'WouffProfileBackup-*' -Directory).Count
  & $start -GameRoot $game -StageOnly -WaitForGameExit
  Check ((Get-Content -Raw -LiteralPath $req).Trim() -eq '0 0 0') 'Unchanged remembered choice reused'
  Check (@(Get-ChildItem -LiteralPath $win -Filter 'WouffProfileBackup-*' -Directory).Count -eq $before) 'No duplicate unchanged backup'
  & $start -GameRoot $game -StageOnly -RegisterForRestart
  $installedRoot=Join-Path $win 'WouffProfileLauncher/v2'
  Check (@(Get-ChildItem -LiteralPath $installedRoot -File -Recurse).Count -eq 7) 'All seven restart kit files registered'
  & $start -GameRoot $game -StageOnly -RegisterForRestart
  Check (@(Get-ChildItem -LiteralPath (Split-Path -Parent $installedRoot) -Directory).Count -eq 1) 'Registration is idempotent'
  $failed=$false;try{& $start -GameRoot $game -StageOnly -Selection '0 1 0' -SteamWrappedExe (Join-Path $root 'wrong.exe')}catch{$failed=$true}
  Check $failed 'Invalid wrapped exe rejected before staging'
  Check ((Get-Content -Raw -LiteralPath $req).Trim() -eq '0 0 0') 'Invalid wrapper leaves saved profile unchanged'
  $installedStart=Join-Path $installedRoot 'Start-Wouff-Profile.ps1'
  & $installedStart -GameRoot $game -StageOnly -Selection '0 0 0' -RememberChoice -WaitForGameExit
  Check (Test-Path -LiteralPath $installedStart -PathType Leaf) 'Registered launcher works from its own directory'
  $installedBat=Join-Path $installedRoot 'Start-Wouff-Profile.bat'
  [IO.File]::AppendAllText($installedBat,"changed")
  $failed=$false;try{& $start -GameRoot $game -StageOnly -RegisterForRestart}catch{$failed=$true}
  Check ($failed -and (Get-Content -Raw -LiteralPath $installedBat).EndsWith('changed')) 'Changed registration refused without overwriting'
  # An actual child PowerShell proves the native readiness protocol. No real game is running.
  $engine=(Get-Process -Id $PID).Path
  function New-Ticket {
    for($i=0;$i -lt 100;$i++){
      $file=Join-Path ([IO.Path]::GetTempPath()) ('WPF{0:X4}.tmp' -f (Get-Random -Minimum 0 -Maximum 65536))
      try{$handle=[IO.File]::Open($file,[IO.FileMode]::CreateNew);$handle.Dispose();return $file}catch [IO.IOException]{}
    }
    throw 'Unable to create fixture ticket.'
  }
  function Wait-Ready($proc,[string]$ticket){
    $clock=[Diagnostics.Stopwatch]::StartNew()
    while($clock.Elapsed.TotalSeconds -lt 7 -and -not $proc.HasExited){
      try{if([IO.File]::ReadAllText($ticket) -ceq "READY:$($proc.Id)"){return $true}}catch [IO.IOException]{}
      Start-Sleep -Milliseconds 100
    }
    return $false
  }
  $ticket=New-Ticket
  $childArgs=@('-NoLogo','-NoProfile','-NonInteractive','-File',('"{0}"' -f $start),'-GameRoot',('"{0}"' -f $game),'-StageOnly','-Selection','"0 1 0"','-WaitForGameExit','-ReadyFile',('"{0}"' -f $ticket))
  $child=Start-Process -FilePath $engine -ArgumentList $childArgs -PassThru -RedirectStandardOutput (Join-Path $root 'child-out.txt') -RedirectStandardError (Join-Path $root 'child-err.txt')
  $null=$child.Handle
  try{
    Check (Wait-Ready $child $ticket) 'Child script sends readiness ticket'
    Check ((Get-Content -Raw -LiteralPath $req).Trim() -eq '0 0 0') 'No PAK staging before acknowledgement'
    [IO.File]::WriteAllText($ticket,"GO:$($child.Id)")
    $finished=$child.WaitForExit(15000);$child.Refresh();Write-Host "Child exit: $finished code=$($child.ExitCode)";Get-Content -LiteralPath (Join-Path $root 'child-out.txt')|Write-Host;Get-Content -LiteralPath (Join-Path $root 'child-err.txt')|Write-Host
    Check ($finished -and (Get-Content -Raw -LiteralPath (Join-Path $root 'child-out.txt')) -match 'PROFILE_LAUNCHER_STAGED 0 1 0') 'Child applies profile after acknowledged restart'
    Check ((Get-Content -Raw -LiteralPath $req).Trim() -eq '0 1 0' -and -not(Test-Path -LiteralPath $ticket)) 'Acknowledged profile and ticket cleanup'
  }finally{if(Test-Path -LiteralPath $ticket){Remove-Item -LiteralPath $ticket -Force};if(-not $child.HasExited){$child.WaitForExit(15000)|Out-Null}}
  & $start -GameRoot $game -StageOnly -Selection '0 0 0' -RememberChoice
  $ticket=New-Ticket
  $childArgs[-1]=('"{0}"' -f $ticket)
  $child=Start-Process -FilePath $engine -ArgumentList $childArgs -PassThru -RedirectStandardOutput (Join-Path $root 'child-cancel-out.txt') -RedirectStandardError (Join-Path $root 'child-cancel-err.txt')
  $null=$child.Handle
  try{
    Check (Wait-Ready $child $ticket) 'Cancellation child reaches readiness'
    Remove-Item -LiteralPath $ticket -Force
    $finished=$child.WaitForExit(15000);$cancelError=Get-Content -Raw -LiteralPath (Join-Path $root 'child-cancel-err.txt')
    Check ($finished -and $cancelError -match 'Restart was not acknowledged' -and (Get-Content -Raw -LiteralPath $req).Trim() -eq '0 0 0') 'Cancelled restart never stages a profile'
  }finally{if(Test-Path -LiteralPath $ticket){Remove-Item -LiteralPath $ticket -Force};if(-not $child.HasExited){$child.WaitForExit(15000)|Out-Null}}
  & $start -GameRoot $game -StageOnly -Selection '0 1 0' -RememberChoice
  Check (Test-Path -LiteralPath (Join-Path $paks 'Wouff_gpt_P.pak')) 'GPT stage selected exact hash'
  Check (-not(Test-Path -LiteralPath (Join-Path $paks 'Wouff_jnkprod_P.pak'))) 'No other B-Hop profile active'
  & $start -GameRoot $game -StageOnly -Selection '0 2 0' -RememberChoice
  Check ((Test-Path -LiteralPath (Join-Path $paks 'Wouff_jnkprod_P.pak')) -and -not(Test-Path -LiteralPath (Join-Path $paks 'Wouff_gpt_P.pak'))) 'Profile switch retains one active PAK'
  $manual=Join-Path $paks 'ChainedTogether-BHop-Strict-Revert-GPT-v03_P.pak'
  Copy-Item -LiteralPath (Join-Path $store ([IO.Path]::GetFileName($manual))) -Destination $manual
  & $start -GameRoot $game -StageOnly -Selection '0 0 0' -RememberChoice
  Check (-not(Test-Path -LiteralPath $manual)) 'Known manually installed PAK moved out of active folder'
  Check ((Get-ChildItem -LiteralPath $win -Filter ([IO.Path]::GetFileName($manual)) -Recurse -File).Count -ge 1) 'Known manual PAK preserved in backup'
  $bad=Join-Path $paks 'unknown-bhop_P.pak';[IO.File]::WriteAllText($bad,'unrecognized fixture')
  $failed=$false;try{& $start -GameRoot $game -StageOnly -Selection '0 1 0'}catch{$failed=$true}
  Check $failed 'Unrecognized conflicting PAK rejected'
  Check ((Get-Content -Raw -LiteralPath $bad) -eq 'unrecognized fixture') 'Unknown PAK untouched'
  Check ((Get-Content -Raw -LiteralPath $req).Trim() -eq '0 0 0') 'Profile request rolled back after failure'
  Remove-Item -LiteralPath $bad
  $failed=$false;try{& $start -GameRoot $game -StageOnly -Selection '1 1 0'}catch{$failed=$true}
  Check $failed 'Modified Race remains locked'
  $gpt=Join-Path $store 'ChainedTogether-BHop-Strict-Revert-GPT-v03_P.pak'
  [IO.File]::WriteAllText($gpt,'corrupted fixture')
  $failed=$false;try{& $start -GameRoot $game -StageOnly -Selection '0 1 0'}catch{$failed=$true}
  Check $failed 'Incorrect source PAK hash rejected'
  $rawManaged=Get-Content -Raw -LiteralPath $managed
  $installed=@(Get-ChildItem -LiteralPath $paks -Filter 'Wouff_*_P.pak' -File)
  Write-Host "Managed manifest: $rawManaged, installed owned PAK count: $($installed.Count)"
  Check ((($rawManaged -replace '\s','') -eq '[]') -and $installed.Count -eq 0) 'Managed profile stays Vanilla'
  Write-Host "PROFILE_LAUNCHER_TESTS_OK checks=$checks"
}finally{Remove-Item -LiteralPath $root -Recurse -Force}
