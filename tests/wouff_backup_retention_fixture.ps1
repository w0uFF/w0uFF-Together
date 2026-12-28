$ErrorActionPreference='Stop'
$root=Join-Path ([IO.Path]::GetTempPath()) ('wouff-backup-fixture-'+[guid]::NewGuid().ToString('N'))
$script=Join-Path $PSScriptRoot '../next/overlay/installer/v4/Install-Wouff-Together.ps1'
$tokens=$null;$errors=$null
$ast=[System.Management.Automation.Language.Parser]::ParseFile($script,[ref]$tokens,[ref]$errors)
if($errors.Count){throw ($errors|Out-String)}
foreach($name in @('Hash','PlainFile','SafeDirectory','Get-VerifiedWouffDllHashes','Remove-VerifiedWouffDllBackups')){
  $node=$ast.Find({param($n) $n -is [System.Management.Automation.Language.FunctionDefinitionAst] -and $n.Name -eq $name},$true)
  if(-not $node){throw "Missing helper: $name"}
  . ([ScriptBlock]::Create($node.Extent.Text))
}
function Check([bool]$ok,[string]$message){if(-not $ok){throw $message};Write-Host "PASS $message"}
function Backup([string]$bytes,[int]$index,[datetime]$when){
  $file=Join-Path $root ('d3d12-before-wouff-'+$index.ToString('x32')+'.bak')
  [IO.File]::WriteAllText($file,$bytes)
  (Get-Item -LiteralPath $file).LastWriteTimeUtc=$when
  (Get-Item -LiteralPath $file).CreationTimeUtc=$when
  return $file
}
try{
  New-Item -ItemType Directory -Path $root|Out-Null
  $now=[datetime]::UtcNow
  $a=Backup 'known A' 1 ($now.AddMinutes(-60))
  $b=Backup 'known B' 2 ($now.AddMinutes(-40))
  $c=Backup 'known C' 3 ($now.AddMinutes(-30))
  $d=Backup 'known D' 4 ($now.AddMinutes(-10))
  $dupe=Backup 'known D' 5 ($now.AddMinutes(-20))
  $activeDupe=Backup 'current DLL' 6 ($now.AddMinutes(-5))
  $unknown=Backup 'unknown third-party' 7 $now
  $sameTimeDuplicate=Backup 'known C' 8 ($now.AddMinutes(-30))
  $active=Join-Path $root 'd3d12.dll';[IO.File]::WriteAllText($active,'current DLL')
  $disabled=Join-Path $root 'WouffDisabledD3D12.bin';[IO.File]::WriteAllText($disabled,'known A')
  $wrongName=Join-Path $root 'd3d12-before-wouff-not-a-guid.bak';[IO.File]::WriteAllText($wrongName,'known A')
  $userBackup=Join-Path $root 'my-custom-backup.bak';[IO.File]::WriteAllText($userBackup,'known A')
  $known=@((Hash $a),(Hash $b),(Hash $c),(Hash $d),(Hash $active))
  $official=@(Get-VerifiedWouffDllHashes (Hash $active))
  Check ($official.Count -ge 53 -and $official -contains (Hash $active)) 'embedded historical identities and verified candidate present'
  $link=Join-Path $root ('d3d12-before-wouff-'+'9'.PadLeft(32,'0')+'.bak')
  $linkCreated=$false
  try{New-Item -ItemType SymbolicLink -Path $link -Target $b -ErrorAction Stop|Out-Null;$linkCreated=$true}catch{}
  if($linkCreated){Check (-not(PlainFile $link)) 'reparse backup excluded'}
  $removed=Remove-VerifiedWouffDllBackups $root $known (Hash $active)
  Check ($removed -eq 4) 'old distinct, duplicate, active duplicate and deterministic tie pruned'
  Check ((Test-Path $b) -and (Test-Path $c) -and (Test-Path $d) -and -not(Test-Path $a) -and -not(Test-Path $dupe) -and -not(Test-Path $sameTimeDuplicate)) 'three newest distinct prior hashes retained; stable tie order'
  Check ((Test-Path $unknown) -and (Test-Path $wrongName) -and (Test-Path $userBackup) -and (Test-Path $active) -and (Test-Path $disabled)) 'unknown content, wrong names, user backups, active and disabled preserved'
  if($linkCreated){Check ((Get-Item -LiteralPath $link -Force).Attributes -band [IO.FileAttributes]::ReparsePoint) 'symlink untouched'}
  Check ((Remove-VerifiedWouffDllBackups $root $known (Hash $active)) -eq 0) 'repeated install remains idempotent'
  Write-Host 'WOUFF_BACKUP_RETENTION_PASS'
}finally{Remove-Item -LiteralPath $root -Recurse -Force -ErrorAction SilentlyContinue}
