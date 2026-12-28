param(
  [Parameter(Mandatory=$true)][string]$GameRoot,
  [Parameter(Mandatory=$true)][string]$CandidateDll,
  [Parameter(Mandatory=$true)][ValidatePattern('^[0-9a-fA-F]{64}$')][string]$ExpectedDllSha256,
  [switch]$AllowRecoveryPrompt,
  [switch]$BackupLauncher
)
$ErrorActionPreference='Stop'
$Expected=$ExpectedDllSha256.ToLowerInvariant()
function Hash([string]$file){(Get-FileHash -LiteralPath $file -Algorithm SHA256).Hash.ToLowerInvariant()}
function PlainFile([string]$file){(Test-Path -LiteralPath $file -PathType Leaf) -and -not ((Get-Item -LiteralPath $file).Attributes -band [IO.FileAttributes]::ReparsePoint)}
function SafeDirectory([string]$folder){(Test-Path -LiteralPath $folder -PathType Container) -and -not ((Get-Item -LiteralPath $folder).Attributes -band [IO.FileAttributes]::ReparsePoint)}
if(Get-Process -Name 'ChainedTogether','ChainedTogether-Win64-Shipping' -ErrorAction SilentlyContinue){throw 'Close Chained Together before installing.'}
$GameRoot=[IO.Path]::GetFullPath($GameRoot)
$win64=Join-Path $GameRoot 'ChainedTogether/Binaries/Win64'
if(-not(SafeDirectory $win64) -or -not(PlainFile (Join-Path $win64 'ChainedTogether-Win64-Shipping.exe')) -or
   -not(SafeDirectory (Join-Path $GameRoot 'ChainedTogether/Content/Paks'))){throw 'Invalid or linked game folder. No files changed.'}
if(-not(PlainFile $CandidateDll) -or (Hash $CandidateDll) -ne $Expected){throw 'DLL checksum mismatch. No files changed.'}
$launcher=Join-Path $win64 'WouffProfileLauncher/v3'
$start=Join-Path $PSScriptRoot 'Start-Wouff-Profile.ps1'
$apply=Join-Path $PSScriptRoot 'Apply-Wouff-Profile.ps1'
$cs=Join-Path $PSScriptRoot 'SteamProfileLauncher.cs'
if((Hash $start) -ne 'd9e4e178ad09e3b3a5dba9e6e3ede52f073547cb816697d082180dd66db0628d' -or
   (Hash $apply) -ne '9aedb58ed937bb99a5bce9a65c5f5a291d40bdb266b156d1e7e0d4a34db80e7e' -or
   (Hash $cs) -ne '69996bb18157a362ad8a790db33e1902559ca1e90cf2f1a54b5afcebd2d3ad3c'){throw 'Launcher support script checksum mismatch. No files changed.'}
$destWrapper=Join-Path $launcher 'WouffSteamLauncher.exe'
$marker=Join-Path $launcher 'WouffSteamLauncher.source.sha256'
$binaryMarker=Join-Path $launcher 'WouffSteamLauncher.binary.sha256'
$csHash=Hash $cs
$oldSource='e7ff16729a56337a77217126172a72a4e6eb4f0ffbc32b320a4322ea6d866a2f'
$previousSource='2292aa238cf697ca4156b272d8901305d2507256608f592ce61eb1cfd42b39d7'
$currentPublicSource='41aa34eb7d51376276963722b9c0a34bfd7bf5ebcf66758ec5a22d6460a4ec75'
$latestPublicSource='8b83a32ee244ed8184031d6ecab5ee42a7a2d79490aae77f6e6238eb0908516a'
$focusPublicSource='3aad40510b3dc7bdc45e1e347555ba09407ace9427baaf693d630c465c6ebffb'
$beta53Source='9b87d315564028b405fdb15856434c6f5ae0c8916fd6f8629b51643d507736f3'
$channelPreviousSource='b09b2911e723310f6f3c81b23054d79ea41e5bb3c0514a04197822efb1d9dae9'
$introVideoSource='a7c11b44d4550457b4fd25211388afbfe824dfe40a02c9d206ef967987586db6'
$beta20Source='5329854b0c1ed982355f7ae749b3c2efa384918d83410c3a6833379ae83e79a1'
$beta19Source='ca695aed343f6a56da657b073db9e84d2d1c0410f5886f3b58905e62e9163b6f'
$beta15Source='a1ae3e75a4ac918d964bb93b965171f2b8d1deebf5d168c3511fa81339d684de'
$existingSource=''
$repairReason=''
$launcherParent=Split-Path -Parent $launcher
if((Test-Path -LiteralPath $launcherParent) -and -not(SafeDirectory $launcherParent)){throw 'Launcher parent folder is linked or unsafe. No files changed.'}
if((Test-Path -LiteralPath $launcher) -and -not(SafeDirectory $launcher)){throw 'Launcher folder is linked or unsafe. No files changed.'}
if(Test-Path -LiteralPath $destWrapper){
  if(-not(PlainFile $destWrapper) -or -not(PlainFile $marker)){$repairReason='The existing launcher identity is missing or unverified.'}
  else{
    $existingSource=(Get-Content -Raw -LiteralPath $marker).Trim()
    if($existingSource -ne $csHash -and $existingSource -ne $oldSource -and $existingSource -ne $previousSource -and $existingSource -ne $currentPublicSource -and $existingSource -ne $latestPublicSource -and $existingSource -ne $focusPublicSource -and $existingSource -ne $beta53Source -and $existingSource -ne $beta15Source -and $existingSource -ne $channelPreviousSource -and $existingSource -ne $beta19Source -and $existingSource -ne $beta20Source -and $existingSource -ne $introVideoSource){$repairReason='The existing launcher version is unrecognized.'}
    elseif($existingSource -ne $oldSource -and (-not(PlainFile $binaryMarker) -or (Get-Content -Raw -LiteralPath $binaryMarker).Trim() -ne (Hash $destWrapper))){$repairReason='The launcher binary or checksum metadata is modified or missing.'}
  }
}
# Mirror the trusted registration migration policy from the checksum-verified
# launcher script so one consent repairs the wrapper AND all support files.
$legacyStart=@('2486257fbf3802c75541345a926596050067bba73dc1dbc736f7fab890f92fa6','68e73d3cec750af26ca7d74fa4619c3021a9081050d94e07129b423054362cf4','df0e78ef01e2d201d4906c650103ddac060f314868a5d86c0153cbe742661529','0f7b7c9e6203edb5b5bac525eed0c9a2f300088769b949b1d00786913c3a2256','11a91e415bf6c883728169c73fae1e0a033d05087f1f2fea50262bc32c1b8dc7','8b38c4f371b978c9d4d88e607707914507fec51f5305748577a24be33446cb51','7a2fd4b7587d3dcb7ac2cf7ebe74dfd92a88cd07240aa075ff4e484451b25de4','b6ce7ba04679fc2e9807a921086d7b75aacefa46e325bee07726094bd44556a4','75172786a211827fed3bb81363e2c1a4fd6669ff32e5ffd09dc333eaf2828a51','8ed6e38f746f44cb22e7aa624387e51b46ed25344ac9c818cc4fadd8288a1400','19cd04ca0bc462d7b1057a2a71dee3c02f542a3f1a4cdfc032eefc6f2205499c','100069bf4f3edf1edda7bff8f2f57d0b59e59a351ff38dc1cf603cc8c14cb638')
$legacyApply='90542f424dbad23d58ab880ed718f2270a2ac0a9303eeec248e2713941f1a157'
if(Test-Path -LiteralPath $launcher){
  foreach($name in @('Start-Wouff-Profile.ps1','Start-Wouff-Profile.bat','Apply-Wouff-Profile.ps1','PakProfiles/ChainedTogether-Race-1to4-GPT_P.pak','PakProfiles/ChainedTogether-BHop-Strict-Revert-GPT-v03_P.pak','PakProfiles/JnkProd-BHop_P.pak')){
    $existing=Join-Path $launcher $name;$approved=Join-Path $PSScriptRoot $name
    if(-not(PlainFile $existing)){$repairReason='The launcher installation is incomplete or unsafe.';break}
    $existingHash=Hash $existing
    if($existingHash -ne (Hash $approved) -and -not($name -eq 'Start-Wouff-Profile.ps1' -and $legacyStart -contains $existingHash) -and -not($name -eq 'Apply-Wouff-Profile.ps1' -and $existingHash -eq $legacyApply)){$repairReason='The existing launcher support files differ from known versions.';break}
  }
}
$repairBackup=''
$repairComplete=$false
if($repairReason){
  if(-not $BackupLauncher -and $AllowRecoveryPrompt){
    Add-Type -AssemblyName System.Windows.Forms
    $answer=[Windows.Forms.MessageBox]::Show("$repairReason`n`nBack up the existing launcher folder and reinstall Wouff Together? No existing launcher files will be deleted.","Repair Wouff Together launcher",[Windows.Forms.MessageBoxButtons]::YesNo,[Windows.Forms.MessageBoxIcon]::Question,[Windows.Forms.MessageBoxDefaultButton]::Button2)
    $BackupLauncher=$answer -eq [Windows.Forms.DialogResult]::Yes
  }
  if(-not $BackupLauncher){Write-Output 'WOUFF_REPAIR_DECLINED';exit 2}
  $repairBackup=Join-Path $launcherParent ('v3-before-reinstall-'+[guid]::NewGuid().ToString('N'))
}
$work=Join-Path ([IO.Path]::GetTempPath()) ('WouffInstall-'+[guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Path $work|Out-Null
try{
  $wrapper=Join-Path $work 'WouffSteamLauncher.exe'
  Add-Type -Path $cs -OutputAssembly $wrapper -OutputType WindowsApplication -ReferencedAssemblies 'System.dll','System.Windows.Forms.dll'
  if(-not(PlainFile $wrapper)){throw 'Could not compile launcher.'}
  $recovery=Start-Process -FilePath $wrapper -ArgumentList ('--recover-intro "'+$GameRoot+'"') -Wait -PassThru
  if($recovery.ExitCode -ne 0){throw 'Intro video recovery must complete before updating the launcher.'}
  if($repairBackup){
    if(-not(SafeDirectory $launcher)){throw 'Launcher folder changed before recovery.'}
    [IO.Directory]::Move($launcher,$repairBackup)
    $existingSource=''
  }
  & $start -GameRoot $GameRoot -InstallOnly
  if($repairBackup){
    # Preserve the selected update channel and exact local Steam registration records.
    $channel=Join-Path $repairBackup 'UpdateChannel.txt'
    if((PlainFile $channel) -and ((Get-Content -Raw -LiteralPath $channel).Trim() -in @('Dev','Public'))){Copy-Item -LiteralPath $channel -Destination (Join-Path $launcher 'UpdateChannel.txt')}
    foreach($record in (Get-ChildItem -LiteralPath $repairBackup -Filter 'SteamRegistration-*.bin' -File)){
      if((PlainFile $record.FullName) -and $record.Name -match '^SteamRegistration-[0-9]+\.bin
  if(-not(PlainFile $destWrapper) -or $existingSource -ne $csHash){
    $stage=Join-Path $launcher ('WouffSteamLauncher-'+[guid]::NewGuid().ToString('N')+'.tmp')
    try{
      Copy-Item -LiteralPath $wrapper -Destination $stage
      if((Hash $stage) -ne (Hash $wrapper)){throw 'Launcher staging verification failed.'}
      if(Test-Path -LiteralPath $destWrapper){[IO.File]::Replace($stage,$destWrapper,("$destWrapper.old."+[guid]::NewGuid().ToString('N')+'.bak'))}
      else{[IO.File]::Move($stage,$destWrapper)}
    }finally{if(Test-Path -LiteralPath $stage){Remove-Item -LiteralPath $stage -Force}}
    [IO.File]::WriteAllText($marker,$csHash)
    [IO.File]::WriteAllText($binaryMarker,(Hash $destWrapper))
  }
  if(Get-Process -Name 'ChainedTogether','ChainedTogether-Win64-Shipping' -ErrorAction SilentlyContinue){throw 'Game opened during installation. Close and retry.'}
  $dest=Join-Path $win64 'd3d12.dll'
  if((Test-Path -LiteralPath $dest) -and -not(PlainFile $dest)){throw 'DLL path is not a regular file.'}
  if(-not(Test-Path -LiteralPath $dest) -or (Hash $dest) -ne $Expected){
    $stage=Join-Path $win64 ('d3d12-wouff-stage-'+[guid]::NewGuid().ToString('N')+'.dll')
    try{
      Copy-Item -LiteralPath $CandidateDll -Destination $stage
      if((Hash $stage) -ne $Expected){throw 'Staged DLL checksum mismatch.'}
      if(Test-Path -LiteralPath $dest){
        $backup=Join-Path $win64 ('d3d12-before-wouff-'+[guid]::NewGuid().ToString('N')+'.bak')
        [IO.File]::Replace($stage,$dest,$backup)
        Write-Host "Previous DLL backed up: $backup"
      }else{[IO.File]::Move($stage,$dest)}
    }finally{if(Test-Path -LiteralPath $stage){Remove-Item -LiteralPath $stage -Force}}
  }
  if((Hash $dest) -ne $Expected){throw 'Installed DLL verification failed.'}
  # Record the checked active binary for reversible Mod On/Off. Preserve any
  # prior disabled binary as a backup before updating the marker.
  $disabled=Join-Path $win64 'WouffDisabledD3D12.bin'
  if(Test-Path -LiteralPath $disabled){
    if(-not(PlainFile $disabled)){throw 'Disabled DLL path is not a regular file.'}
    [IO.File]::Move($disabled,("$disabled.before-update."+[guid]::NewGuid().ToString('N')+'.bak'))
  }
  [IO.File]::WriteAllText((Join-Path $win64 'WouffInstalledDll.sha256'),$Expected)
  $repairComplete=$true
  Write-Host 'WOUFF_INSTALL_FILES_OK'
}finally{
  if($repairBackup -and -not $repairComplete -and (SafeDirectory $repairBackup)){
    if(Test-Path -LiteralPath $launcher){[IO.Directory]::Move($launcher,($launcher+'.failed-reinstall-'+[guid]::NewGuid().ToString('N')))}
    [IO.Directory]::Move($repairBackup,$launcher)
  }
  Remove-Item -LiteralPath $work -Recurse -Force -ErrorAction SilentlyContinue}
){Copy-Item -LiteralPath $record.FullName -Destination (Join-Path $launcher $record.Name)}
    }
  }
  if(-not(PlainFile $destWrapper) -or $existingSource -ne $csHash){
    $stage=Join-Path $launcher ('WouffSteamLauncher-'+[guid]::NewGuid().ToString('N')+'.tmp')
    try{
      Copy-Item -LiteralPath $wrapper -Destination $stage
      if((Hash $stage) -ne (Hash $wrapper)){throw 'Launcher staging verification failed.'}
      if(Test-Path -LiteralPath $destWrapper){[IO.File]::Replace($stage,$destWrapper,("$destWrapper.old."+[guid]::NewGuid().ToString('N')+'.bak'))}
      else{[IO.File]::Move($stage,$destWrapper)}
    }finally{if(Test-Path -LiteralPath $stage){Remove-Item -LiteralPath $stage -Force}}
    [IO.File]::WriteAllText($marker,$csHash)
    [IO.File]::WriteAllText($binaryMarker,(Hash $destWrapper))
  }
  if(Get-Process -Name 'ChainedTogether','ChainedTogether-Win64-Shipping' -ErrorAction SilentlyContinue){throw 'Game opened during installation. Close and retry.'}
  $dest=Join-Path $win64 'd3d12.dll'
  if((Test-Path -LiteralPath $dest) -and -not(PlainFile $dest)){throw 'DLL path is not a regular file.'}
  if(-not(Test-Path -LiteralPath $dest) -or (Hash $dest) -ne $Expected){
    $stage=Join-Path $win64 ('d3d12-wouff-stage-'+[guid]::NewGuid().ToString('N')+'.dll')
    try{
      Copy-Item -LiteralPath $CandidateDll -Destination $stage
      if((Hash $stage) -ne $Expected){throw 'Staged DLL checksum mismatch.'}
      if(Test-Path -LiteralPath $dest){
        $backup=Join-Path $win64 ('d3d12-before-wouff-'+[guid]::NewGuid().ToString('N')+'.bak')
        [IO.File]::Replace($stage,$dest,$backup)
        Write-Host "Previous DLL backed up: $backup"
      }else{[IO.File]::Move($stage,$dest)}
    }finally{if(Test-Path -LiteralPath $stage){Remove-Item -LiteralPath $stage -Force}}
  }
  if((Hash $dest) -ne $Expected){throw 'Installed DLL verification failed.'}
  # Record the checked active binary for reversible Mod On/Off. Preserve any
  # prior disabled binary as a backup before updating the marker.
  $disabled=Join-Path $win64 'WouffDisabledD3D12.bin'
  if(Test-Path -LiteralPath $disabled){
    if(-not(PlainFile $disabled)){throw 'Disabled DLL path is not a regular file.'}
    [IO.File]::Move($disabled,("$disabled.before-update."+[guid]::NewGuid().ToString('N')+'.bak'))
  }
  [IO.File]::WriteAllText((Join-Path $win64 'WouffInstalledDll.sha256'),$Expected)
  $repairComplete=$true
  Write-Host 'WOUFF_INSTALL_FILES_OK'
}finally{
  if($repairBackup -and -not $repairComplete -and (SafeDirectory $repairBackup)){
    if(Test-Path -LiteralPath $launcher){[IO.Directory]::Move($launcher,($launcher+'.failed-reinstall-'+[guid]::NewGuid().ToString('N')))}
    [IO.Directory]::Move($repairBackup,$launcher)
  }
  Remove-Item -LiteralPath $work -Recurse -Force -ErrorAction SilentlyContinue
}
