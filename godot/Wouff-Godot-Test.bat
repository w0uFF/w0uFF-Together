@echo off
setlocal
set "WOUFF_TEST_BAT=%~f0"
powershell.exe -NoLogo -NoProfile -Command "$ErrorActionPreference='Stop'; try { $lines=@(Get-Content -LiteralPath $env:WOUFF_TEST_BAT); $i=[Array]::IndexOf($lines,'# WOUFF_POWERSHELL'); if($i -lt 0){throw 'Launcher script marker missing.'}; & ([scriptblock]::Create(($lines[($i+1)..($lines.Length-1)] -join [Environment]::NewLine))); exit 0 } catch { Write-Host ('FAILED: '+$_.Exception.Message) -ForegroundColor Red; exit 1 }"
if errorlevel 1 (
  echo The launcher stopped safely. No Steam files or saves were changed.
  if not "%WOUFF_LAUNCHER_VERIFY_ONLY%"=="1" if not "%WOUFF_LAUNCHER_SELFTEST%"=="1" pause
  exit /b 1
)
exit /b 0
# WOUFF_POWERSHELL
$ErrorActionPreference='Stop'
if($env:WOUFF_LAUNCHER_SELFTEST -eq '1'){Write-Host 'LAUNCHER_BOOTSTRAP_OK';return}
$root=Join-Path $env:LOCALAPPDATA 'WouffPracticeLab'
New-Item -ItemType Directory -Force $root | Out-Null
$api='https://api.github.com/repos/w0uFF/w0uFF-Together/releases?per_page=100'
$headers=@{'User-Agent'='Wouff-Practice-Lab-Launcher';'Accept'='application/vnd.github+json'}
Write-Host 'Finding the latest verified Godot Practice Lab preview...'
$releases=Invoke-RestMethod -Uri $api -Headers $headers
$release=@($releases | Where-Object { -not $_.draft -and $_.prerelease -and $_.tag_name -match '^godot-lab-dev-[0-9]+(?:[.-][0-9]+)*$' -and @($_.assets|Where-Object name -eq 'Wouff-Godot-Project.zip').Count -eq 1 -and @($_.assets|Where-Object name -eq 'SHA256SUMS.txt').Count -eq 1 } | Sort-Object published_at -Descending | Select-Object -First 1)
if($release.Count -ne 1){throw 'No verified Godot preview has been published yet.'}
$release=$release[0]
$tag=$release.tag_name
$asset=($release.assets|Where-Object name -eq 'Wouff-Godot-Project.zip')
$checks=($release.assets|Where-Object name -eq 'SHA256SUMS.txt')
$tagPrefix="https://github.com/w0uFF/w0uFF-Together/releases/download/$tag/"
if($asset.browser_download_url -ne ($tagPrefix+'Wouff-Godot-Project.zip') -or $checks.browser_download_url -ne ($tagPrefix+'SHA256SUMS.txt')){throw 'Unexpected release asset URL.'}
$checksumFile=Join-Path $root ("checksum-$tag-$([guid]::NewGuid().ToString('N')).txt")
try {
  Invoke-WebRequest -UseBasicParsing -Uri $checks.browser_download_url -OutFile $checksumFile
  $hashText=(Get-Content -LiteralPath $checksumFile -Raw -Encoding ASCII).Trim()
} finally { if(Test-Path -LiteralPath $checksumFile){Remove-Item -LiteralPath $checksumFile -Force} }
if($hashText -notmatch '(?im)^([0-9a-f]{64})\s+Wouff-Godot-Project\.zip\s*$'){throw 'Project checksum not found.'}
$projectHash=$Matches[1].ToLowerInvariant()
if($asset.digest -and $asset.digest -ine "sha256:$projectHash"){throw 'GitHub asset digest differs from release checksum.'}
function Get-Sha256([string]$Path){
  $stream=[System.IO.File]::OpenRead($Path)
  $sha=[System.Security.Cryptography.SHA256]::Create()
  try { return ([System.BitConverter]::ToString($sha.ComputeHash($stream))).Replace('-','').ToLowerInvariant() }
  finally { $sha.Dispose(); $stream.Dispose() }
}
function Expand-LocalZip([string]$Zip,[string]$Destination){
  Add-Type -AssemblyName System.IO.Compression.FileSystem
  [System.IO.Compression.ZipFile]::ExtractToDirectory($Zip,$Destination)
}
function Confirm-Download([string]$Url,[string]$Path,[string]$Digest){
  if(Test-Path -LiteralPath $Path){if((Get-Sha256 $Path) -ieq $Digest){return}}
  $temp="$Path.download.$([guid]::NewGuid().ToString('N'))"
  try{
    Invoke-WebRequest -UseBasicParsing -Uri $Url -OutFile $temp
    if((Get-Sha256 $temp) -ine $Digest){throw "Checksum mismatch: $Url"}
    Move-Item -LiteralPath $temp -Destination $Path -Force
  }finally{if(Test-Path -LiteralPath $temp){Remove-Item -LiteralPath $temp -Force}}
}
function Expand-Verified([string]$Zip,[string]$Target,[string]$Digest,[string]$Required){
  $marker=Join-Path $Target '.verified-sha256'
  if((Test-Path -LiteralPath $marker) -and (Test-Path -LiteralPath (Join-Path $Target $Required)) -and ((Get-Content -LiteralPath $marker -Raw).Trim() -ieq $Digest)){return}
  if(Test-Path -LiteralPath $Target){throw "Existing cache directory is incomplete: $Target. Keep it as a backup; rename it and retry."}
  $stage="$Target.staging.$([guid]::NewGuid().ToString('N'))"
  Expand-LocalZip $Zip $stage
  if(-not(Test-Path -LiteralPath (Join-Path $stage $Required))){throw "Expected package file missing: $Required"}
  Set-Content -LiteralPath (Join-Path $stage '.verified-sha256') -Value $Digest -Encoding ascii
  Move-Item -LiteralPath $stage -Destination $Target
}
$projectZip=Join-Path $root "project-$tag-$projectHash.zip"
$projectRoot=Join-Path $root "project-$tag-$($projectHash.Substring(0,12))"
Write-Host "Checking $tag..."
Confirm-Download $asset.browser_download_url $projectZip $projectHash
Expand-Verified $projectZip $projectRoot $projectHash 'project\project.godot'
$manifest=Get-Content -LiteralPath (Join-Path $projectRoot 'manifest.json') -Raw|ConvertFrom-Json
if($manifest.version -ne 1 -or $manifest.engine_sha256 -notmatch '^[0-9a-f]{64}$' -or $manifest.engine_url -ne 'https://github.com/godotengine/godot-builds/releases/download/4.8-stable/Godot_v4.8-stable_win64.exe.zip'){throw 'Unsupported or invalid engine manifest.'}
$engineHash=$manifest.engine_sha256.ToLowerInvariant()
$engineZip=Join-Path $root "godot-4.8-$engineHash.zip"
$engineDir=Join-Path $root "godot-4.8-$($engineHash.Substring(0,12))"
Write-Host 'Checking the official Godot 4.8 engine (cached after first download)...'
Confirm-Download $manifest.engine_url $engineZip $engineHash
# The official archive may store the executable in a folder. Validate after extraction.
$engineMarker=Join-Path $engineDir '.verified-sha256'
if(-not((Test-Path -LiteralPath $engineMarker) -and ((Get-Content -LiteralPath $engineMarker -Raw).Trim() -ieq $engineHash))){
  if(Test-Path -LiteralPath $engineDir){throw "Incomplete engine cache: $engineDir. Rename it and retry."}
  $stage="$engineDir.staging.$([guid]::NewGuid().ToString('N'))"
  Expand-LocalZip $engineZip $stage
  if(-not(Get-ChildItem -LiteralPath $stage -Filter 'Godot_v4.8-stable_win64.exe' -Recurse -File)){throw 'Godot executable missing.'}
  Set-Content -LiteralPath (Join-Path $stage '.verified-sha256') -Value $engineHash -Encoding ascii
  Move-Item -LiteralPath $stage -Destination $engineDir
}
$engine=Get-ChildItem -LiteralPath $engineDir -Filter 'Godot_v4.8-stable_win64.exe' -Recurse -File|Select-Object -First 1
if(-not $engine){throw 'Cached Godot executable missing.'}
$catalogue=Join-Path $root 'private_catalogue.json'
$beside=Join-Path (Split-Path -Parent $env:WOUFF_TEST_BAT) 'private_catalogue.json'
if(Test-Path -LiteralPath $beside){if(-not(Test-Path -LiteralPath $catalogue) -or (Get-Sha256 $beside) -ne (Get-Sha256 $catalogue)){Copy-Item -LiteralPath $beside -Destination $catalogue -Force}}
$project=Join-Path $projectRoot 'project'
$argsList=@('--path',('"' + $project + '"'))
if(Test-Path -LiteralPath $catalogue){$argsList+=@('--',('--catalogue="' + $catalogue + '"'))}
Write-Host "Launching $tag. User recordings are preserved."
if($env:WOUFF_LAUNCHER_VERIFY_ONLY -eq '1'){Write-Host 'LAUNCHER_DOWNLOADS_VERIFIED';return}
Start-Process -FilePath $engine.FullName -ArgumentList $argsList -WorkingDirectory $project
