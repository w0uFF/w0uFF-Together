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
# Verified Wouff DLL identities from retained official Public/Dev V1 rows
# through DEV-36-105. Unknown files are never inferred from their name.
function Get-VerifiedWouffDllHashes([string]$ActiveHash,[bool]$NeedHistory){
  $known=@(
    '3a658242f1805f1a560818515e8c1fe1ce4658c21805c7ff2b721c59b5b61b6c',
    'ae5923220aa9b9dc7fd96b2871a5596218dcf45b59dbd4c9debde39c470384a1',
    'd37904717700c441395ea41cbea5622ae30e81321fd129bca3e2070aaa347ca8',
    '2dc79630a88bf19241d4c7152cd8b1560eaf0f5986dd5830ba147075db002aad',
    'e10f66ff3fcdb7f1f014cbfd5268e12818e27f2e89c4411ad09dc91a9892e6e8',
    'db3a206c9beb751067b35f92aad437840e2541a06286c5ae446bc79781f6f8f2',
    '8ea49d496e594177436baf2bf9cfb434bfcacad26a8ae893bdf02572349f181b',
    'd4f8a36e0b396f914e2491803c81c718d79f165073d36236b306d48a9e3ec43c',
    '25220c9afc998f8042a37d1909b20ea4ce3609e9de7eebc5c421eb91f86c3b90',
    '652986b23bbc0f9c4542bb61e83ae782dc371bfd7ab9574309cce61630524f05',
    '9b648b8356bc950cb688ca05ebed9d903e589dedd715693e4d69a448d4327358',
    '7a4d28d3d15330f62e95ea9d8b818248dd4e2d49d4a88394b78dcd492cdd7a44',
    '75530357a543807bfed6880529da8460313e378ca15492e1495c5099a5b88970',
    'df8efc4d5515bfb880edf6e128c51083cc649be97d4c66cb23e0458e02a1e07e',
    'e7224d658c18208381ff28ded5ff4de8b42aced937b3cd2b953f2de150ef65c1',
    '7053ed5c9d169d9f2e94e5348bb16e465bd8a9b9612a022539a9f9ea23513046',
    'eb078130462986a2eb4c68f7d0fcb0e3e9e0301e8473bf559ce822add3b647ca',
    '721555ffd9206efb0f3e207e793b8b9120fef171bcc26d870f96e656fbad6093',
    '23dba9df764406cef34231cd206d124d5102ccfaf53c95a9489640d76abf534e',
    '6b784ab65fddeb1a5407e3ba103f8910e9f53d2b15cecb84d43d45cf3cfd03ff',
    'c621aacc6cd23f4af1ad4bb0981fe751df83e11b50a408d99b29151898d407bb',
    'ff6f71817c66657a3d8b54161b5afde261ccc0502d778ca8f137475d1ddbf024',
    'd9b1fe5ba5a838823e96791b2ba0a9ffbd520f39dfff635dd2a0282d3f71b64a',
    'fa490594cd9006c9b592702721439ba1a3eaaf48ac138378d14de804d1f35ad4',
    '7d098fc627a7886c54b63267f585d6db123442ffc8244acf1225c1ff2f447b6b',
    'bdd1343d4993424270b378f5ef72539357b44cce0986bab136c7a3f495e276fb',
    '846302b1325bd27d9bcbd95cd3512f057985f0790a01c238cb182a1b067bd28e',
    'bb05564d3af279f5a7df0063e59120ce3586a3013703eed15422d2dabf507f3d',
    'a868b91b73c4b23ea0859a32fe406c2132a8f3f237b1b29dbbc32025b5290d9c',
    'f2e0316a021b711c0a616a04937a9be3bdcbdec8bc3e272e8ae9a77216868cf5',
    '69e766a5a964c3c5697be098da829d5f2ccbd44b1dd6bc6362fa6f25001f9eae',
    '6041bbf883fdcc86cb5db0bdbb7fa835dd0dd31832514f7026f05127880abf48',
    '1ef768ba737002f93a433c0140439b8972c95cb31fee4a03a67777171ae4af4f',
    '219dfd6f66009791222cf711a652d8b443a013749bc7b5a0ebd10c3fa4166871',
    '6b6d3d86e29c5e91ed241eaf64dd0286aaf32fe4f13bd1d9977d3319e7895b6e',
    'd33ffeb86031fc48381f1bead7d09160ef908b7b84f9542a17342620181990c5',
    '117f425e16618d9b29171b403b647ffe368784fe819a4eed0f2414483302f5f4',
    '12d74b0c0b78bb70f26e6667810cf5718b6d32bd07d8e7154abc5c7fd1a106d4',
    '0d07507649a23da4576d7e266daed09e3b5abaf23b0e3969138b7968fbb27d11',
    'd90209fd69e5242cdcadc415762a85663581225ce18732d2949c6406c4448529',
    '53c2d150cc08fa5f756e9ffbe7b7d18a04ceb9004010c3848b14fd6c7cd556b9',
    '7b874880562a68af5f194cc0e69a2903cdbd4ce5a66c436ab8914a72ed1c41c9',
    '12ac8a98d717b70fc9d592133fb6af2d3249f626d44eba8bbc425242d775c5a3',
    'ab19e163e6f2abe520e1028bc4326ff6ab5436fa6dbbbfaac631baa5eca2f414',
    '72c573af57cd235d105cd576cbfe7d80dd3665be69a2c68e7708d0d4fed9db2e',
    'c6f3d96b0a0fd7d72f1063c27ad4999c021198b17c786999846f4f503fc1eba3',
    'c525f4b7212eab40f73d74a3974fba2e97b18408a9c59af502e75410e0de62ac',
    '54fe1875f4f8dd0ea6534cc8fb1c6197673b3095ecd20d50297bc2cfdd83da7c',
    'ff1ce8cd3a7324fcbac62afb17ade1163a93039ee2d3d7a86347bd7c0861e8e5',
    '63e3eda49b1e85e404a76b1f86fe93387cead6b9fe1d33ca95788c070f89a501',
    '1ac414e599a5249a6d5df6f1ef7f24910a1638706f26793b01ce0405f60ecc8e',
    '13a25268c11d6a9d399e594aefde582b9059e0dbf31420de056fe5ffd5bcb078'
    $ActiveHash
  )
  # Future versions can be identified from the official bounded manifest.
  # Offline/error/malformed history never grants permission to prune a file.
  if($NeedHistory){
    try{
      $uri='https://raw.githubusercontent.com/w0uFF/w0uFF-Together/release/dev/downloads/updates-v1.tsv'
      $request=[Net.HttpWebRequest]::Create($uri);$request.AllowAutoRedirect=$false;$request.Timeout=4000;$request.ReadWriteTimeout=4000
      $response=$request.GetResponse()
      try{
        if([int]$response.StatusCode -ne 200 -or $response.ContentLength -gt 65536){throw 'Invalid update history'}
        $stream=$response.GetResponseStream();$memory=[IO.MemoryStream]::new()
        try{
          $buffer=New-Object byte[] 4096
          while(($n=$stream.Read($buffer,0,$buffer.Length)) -gt 0){if($memory.Length+$n -gt 65536){throw 'Update history too large'};$memory.Write($buffer,0,$n)}
          $lines=([Text.UTF8Encoding]::new($false,$true).GetString($memory.ToArray())) -split '\r?\n'
          if($lines.Count -gt 257 -or $lines[0] -cne 'WOUFF_UPDATES_V1'){throw 'Invalid update history'}
          $extra=@()
          foreach($line in $lines|Select-Object -Skip 1){
            if(-not $line -or $line.StartsWith('#')){continue}
            if($line -notmatch '^DEV-[0-9]{1,6}-[0-9]{1,6}\t[1-9][0-9]{0,11}\t([0-9a-f]{64})\t[0-9a-f]{64}\t[1-9][0-9]{0,8}$'){throw 'Invalid update history row'}
            $extra+=$Matches[1].ToLowerInvariant()
          }
          $known+=$extra
        }finally{$stream.Dispose();$memory.Dispose()}
      }finally{$response.Dispose()}
    }catch{}
  }
  return $known
}
function Remove-VerifiedWouffDllBackups([string]$Folder,[string[]]$Known,[string]$ActiveHash){
  # Exactly the installer's own GUID backup pattern, never another .bak.
  if(-not(SafeDirectory $Folder) -or (Get-Process -Name 'ChainedTogether','ChainedTogether-Win64-Shipping' -ErrorAction SilentlyContinue)){return 0}
  $valid=@()
  foreach($file in (Get-ChildItem -LiteralPath $Folder -File -Filter 'd3d12-before-wouff-*.bak')){
    if($file.Name -notmatch '^d3d12-before-wouff-[0-9a-f]{32}\.bak$' -or -not(PlainFile $file.FullName)){continue}
    try{$digest=Hash $file.FullName;if($Known -contains $digest){$valid+=@([pscustomobject]@{Path=$file.FullName;Name=$file.Name;Digest=$digest;Written=$file.LastWriteTimeUtc;Created=$file.CreationTimeUtc})}}catch{}
  }
  $ordered=@($valid|Sort-Object @{Expression='Written';Descending=$true},@{Expression='Created';Descending=$true},@{Expression='Name';Descending=$false})
  $keep=@{};$removed=0
  foreach($file in $ordered){
    # Keep one copy of each of the three most recent distinct prior
    # versions. A verified duplicate of the currently installed DLL is
    # redundant and never consumes a rollback slot.
    if($file.Digest -ne $ActiveHash -and -not $keep.ContainsKey($file.Digest) -and $keep.Count -lt 3){$keep[$file.Digest]=$true;continue}
    if(Get-Process -Name 'ChainedTogether','ChainedTogether-Win64-Shipping' -ErrorAction SilentlyContinue){break}
    $quarantine=Join-Path $Folder ('d3d12-wouff-prune-'+[guid]::NewGuid().ToString('N')+'.tmp')
    try{
      if(-not(PlainFile $file.Path) -or (Hash $file.Path) -ne $file.Digest){continue}
      [IO.File]::Move($file.Path,$quarantine)
      # Recheck the atomically isolated file before removing it. If anything
      # changed, restore it instead. Never delete an unverified file.
      if((PlainFile $quarantine) -and (Hash $quarantine) -eq $file.Digest){
        [IO.File]::Delete($quarantine);$removed++
      }
    }catch{}finally{
      if(Test-Path -LiteralPath $quarantine){
        try{if(-not(Test-Path -LiteralPath $file.Path)){[IO.File]::Move($quarantine,$file.Path)}}catch{}
      }
    }
  }
  return $removed
}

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
    elseif(-not(PlainFile $binaryMarker) -or (Get-Content -Raw -LiteralPath $binaryMarker).Trim() -ne (Hash $destWrapper)){$repairReason='The launcher binary or checksum metadata is modified or missing.'}
  }
}
# Mirror the trusted registration migration policy from the checksum-verified
# launcher script so one consent repairs the wrapper AND all support files.
$legacyStart=@('2486257fbf3802c75541345a926596050067bba73dc1dbc736f7fab890f92fa6','68e73d3cec750af26ca7d74fa4619c3021a9081050d94e07129b423054362cf4','df0e78ef01e2d201d4906c650103ddac060f314868a5d86c0153cbe742661529','0f7b7c9e6203edb5b5bac525eed0c9a2f300088769b949b1d00786913c3a2256','11a91e415bf6c883728169c73fae1e0a033d05087f1f2fea50262bc32c1b8dc7','8b38c4f371b978c9d4d88e607707914507fec51f5305748577a24be33446cb51','7a2fd4b7587d3dcb7ac2cf7ebe74dfd92a88cd07240aa075ff4e484451b25de4','b6ce7ba04679fc2e9807a921086d7b75aacefa46e325bee07726094bd44556a4','75172786a211827fed3bb81363e2c1a4fd6669ff32e5ffd09dc333eaf2828a51','8ed6e38f746f44cb22e7aa624387e51b46ed25344ac9c818cc4fadd8288a1400','19cd04ca0bc462d7b1057a2a71dee3c02f542a3f1a4cdfc032eefc6f2205499c','100069bf4f3edf1edda7bff8f2f57d0b59e59a351ff38dc1cf603cc8c14cb638')
$legacyApply='90542f424dbad23d58ab880ed718f2270a2ac0a9303eeec248e2713941f1a157'
if(Test-Path -LiteralPath $launcher){
  if(-not(SafeDirectory (Join-Path $launcher 'PakProfiles'))){$repairReason='The launcher profile folder is missing or unsafe.'}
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
      if((PlainFile $record.FullName) -and $record.Name -match '^SteamRegistration-[0-9]+\.bin$'){Copy-Item -LiteralPath $record.FullName -Destination (Join-Path $launcher $record.Name)}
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
  # Only after the installed DLL, launcher, markers and repair succeeded.
  try{
    $known=@(Get-VerifiedWouffDllHashes $Expected $false)
    $needHistory=$false
    foreach($file in (Get-ChildItem -LiteralPath $win64 -File -Filter 'd3d12-before-wouff-*.bak')){
      if($file.Name -match '^d3d12-before-wouff-[0-9a-f]{32}\.bak$' -and (PlainFile $file.FullName)){
        if($known -notcontains (Hash $file.FullName)){$needHistory=$true;break}
      }
    }
    if($needHistory){$known=@(Get-VerifiedWouffDllHashes $Expected $true)}
    $removed=Remove-VerifiedWouffDllBackups $win64 $known $Expected
    if($removed -gt 0){Write-Host "Removed $removed retired verified Wouff DLL backup(s); unknown files kept."}
  }catch{Write-Host 'Backup cleanup skipped; installation is verified.'}
  Write-Host 'WOUFF_INSTALL_FILES_OK'
}finally{
  if($repairBackup -and -not $repairComplete -and (SafeDirectory $repairBackup)){
    if(Test-Path -LiteralPath $launcher){[IO.Directory]::Move($launcher,($launcher+'.failed-reinstall-'+[guid]::NewGuid().ToString('N')))}
    [IO.Directory]::Move($repairBackup,$launcher)
  }
  Remove-Item -LiteralPath $work -Recurse -Force -ErrorAction SilentlyContinue
}
