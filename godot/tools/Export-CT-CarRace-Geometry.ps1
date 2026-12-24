param([string]$GameRoot = "", [string]$Repak = "", [string]$OutputRoot = "", [string]$PathsFile = "", [string]$ExtraPathsFile = "")
$ErrorActionPreference = 'Stop'
if (-not $Repak) { $Repak = Join-Path $PSScriptRoot 'repak.exe' }
if (-not (Test-Path -LiteralPath $Repak -PathType Leaf)) { throw "repak.exe missing. Extract the entire ZIP first." }
if (-not $OutputRoot) { $OutputRoot = $PSScriptRoot }
if(-not(Test-Path -LiteralPath $OutputRoot -PathType Container)){throw 'Output folder must exist.'}
$roots = [System.Collections.Generic.List[string]]::new()
if ($GameRoot) { $roots.Add($GameRoot) }
if (-not $GameRoot) {
  $steam = @()
  foreach ($reg in @('HKCU:\Software\Valve\Steam','HKLM:\SOFTWARE\WOW6432Node\Valve\Steam')) {
    if (Test-Path $reg) {
      $p = Get-ItemProperty $reg
      foreach ($key in @('SteamPath','InstallPath')) { if ($p.$key) { $steam += $p.$key } }
    }
  }
  if ($env:ProgramFiles) { $steam += (Join-Path $env:ProgramFiles 'Steam') }
  if (${env:ProgramFiles(x86)}) { $steam += (Join-Path ${env:ProgramFiles(x86)} 'Steam') }
  foreach ($s in ($steam | Select-Object -Unique)) {
    if (-not (Test-Path $s)) { continue }
    $roots.Add((Join-Path $s 'steamapps/common/ChainedTogether'))
    $vdf = Join-Path $s 'steamapps/libraryfolders.vdf'
    if (Test-Path $vdf) {
      foreach ($m in [regex]::Matches((Get-Content -Raw -LiteralPath $vdf),'"path"\s*"([^"]+)"')) {
        $lib = $m.Groups[1].Value.Replace('\\','\')
        $roots.Add((Join-Path $lib 'steamapps/common/ChainedTogether'))
      }
    }
  }
}
function Find-Paks([string]$r) {
  foreach ($relative in @('ChainedTogether/Content/Paks','Content/Paks','')) {
    $q = if ($relative) { Join-Path $r $relative } else { $r }
    if (Test-Path -LiteralPath $q -PathType Container) {
      $base = @(Get-ChildItem -LiteralPath $q -File -Filter 'ChainedTogether-Windows*.pak' | Where-Object { $_.Name -notmatch '(?i)_P\.pak$' })
      if ($base.Count) { return $q }
    }
  }
  return $null
}
$paks = $null
foreach ($r in ($roots | Select-Object -Unique)) {
  $paks = Find-Paks $r
  if ($paks) { break }
}
if (-not $paks) {
  $manual = Read-Host 'Paste the ChainedTogether game folder (Steam > Installed Files > Browse)'
  $paks = Find-Paks ($manual.Trim('"'))
}
if (-not $paks) { throw 'Could not locate any original game PAK. No files changed.' }
Write-Host "Reading original PAKs only: $paks"
if(-not $PathsFile){$PathsFile=Join-Path $PSScriptRoot 'CarRace-397m-mesh-paths.txt'}
$requested=@([IO.File]::ReadAllLines([IO.Path]::GetFullPath($PathsFile)))
if($requested.Count -ne 18 -or @($requested|Select-Object -Unique).Count -ne 18 -or @($requested|Where-Object {$_ -notmatch '^(ChainedTogether|Engine)/Content/[A-Za-z0-9_ /.-]+$' -or $_ -match '(^|/)\.\.(/|$)'}).Count -ne 0){throw 'Expected 18 unique selected local mesh packages. No game files changed.'}
if(-not $ExtraPathsFile){$ExtraPathsFile=Join-Path $PSScriptRoot 'CarRace-extra-blueprints.txt'}
if(Test-Path -LiteralPath $ExtraPathsFile -PathType Leaf){
  $extra=@([IO.File]::ReadAllLines([IO.Path]::GetFullPath($ExtraPathsFile)))
  if($extra.Count -lt 1 -or $extra.Count -gt 3 -or @($extra|Select-Object -Unique).Count -ne $extra.Count -or @($extra|Where-Object {$_ -notmatch '^ChainedTogether/Content/Blueprint/[A-Za-z0-9_ /.-]+$' -or $_ -match '(^|/)\.\.(/|$)' -or $requested -contains $_}).Count -ne 0){throw 'Invalid additional Blueprint selection.'}
  $requested+=$extra
}
$stage=Join-Path ([IO.Path]::GetTempPath()) ('CT-Wouff-Region-'+[guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Path $stage|Out-Null
$found=@();$inventory=@();$missing=@($requested)
$files=@(Get-ChildItem -LiteralPath $paks -Filter 'ChainedTogether-Windows*.pak' -File | Where-Object {$_.Name -notmatch '(?i)_P\.pak$'})
function Get-Sha([string]$Path){$s=[IO.File]::OpenRead($Path);$h=[Security.Cryptography.SHA256]::Create();try{return ([BitConverter]::ToString($h.ComputeHash($s))).Replace('-','').ToLowerInvariant()}finally{$h.Dispose();$s.Dispose()}}
foreach($pak in $files){
  $list=@(& $Repak list $pak.FullName 2>$null)
  if($LASTEXITCODE -ne 0){Write-Warning "Unable to read $($pak.Name). No decryption attempted.";continue}
  $inventory+=@($list|Where-Object {$_.EndsWith('.umap',[StringComparison]::OrdinalIgnoreCase)}|ForEach-Object {"$($pak.Name) | $_"})
  foreach($package in @($missing)){
    $asset=@($list|Where-Object {$normal=$_.Replace('\','/'); ($normal -ieq "$package.uasset") -or ($normal.EndsWith("/$package.uasset",[StringComparison]::OrdinalIgnoreCase) -and $normal -notmatch '(^|/)\.\.(/|$)')})
    if($asset.Count -ne 1){continue}
    $stem=$asset[0].Substring(0,$asset[0].Length-7)
    $matches=@($asset[0]);foreach($ext in @('.uexp','.ubulk','.uptnl')){if($list -contains ($stem+$ext)){$matches+=($stem+$ext)}}
    $dest=Join-Path $stage ([IO.Path]::GetFileNameWithoutExtension($pak.Name))
    $repakArgs=@('unpack','--output',$dest);foreach($m in $matches){$repakArgs+=@('--include',$m)};$repakArgs+=$pak.FullName
    & $Repak @repakArgs
    if($LASTEXITCODE -ne 0){throw "Could not extract exact package $package."}
    $hashes=@();foreach($m in $matches){$path=Join-Path $dest $m;if(-not(Test-Path -LiteralPath $path -PathType Leaf)){throw "Missing $m"};$hashes+=@{Path=$m;SHA256=(Get-Sha $path);Bytes=(Get-Item -LiteralPath $path).Length}}
    $found+=@{Package=$package;Archive=$pak.Name;Assets=$hashes};$missing=@($missing|Where-Object {$_ -ne $package})
  }
}
[IO.File]::WriteAllLines((Join-Path $stage 'Map-Package-Inventory.txt'),[string[]]$inventory,[Text.UTF8Encoding]::new($false))
$build='Unknown'
$cursor=[IO.DirectoryInfo]::new($paks)
while($cursor -and $cursor.Name -ne 'steamapps'){$cursor=$cursor.Parent}
if($cursor){$manifestPath=Join-Path $cursor.FullName 'appmanifest_2567870.acf';if(Test-Path -LiteralPath $manifestPath){$m=[regex]::Match((Get-Content -Raw -LiteralPath $manifestPath),'"buildid"\s*"([0-9]+)"');if($m.Success){$build=$m.Groups[1].Value}}}
@{Source='Original PAK only; targeted calibration meshes';SteamBuild=$build;Packages=$found;Missing=$missing}|ConvertTo-Json -Depth 6|Set-Content -Encoding UTF8 (Join-Path $stage 'manifest.json')
if(-not $found.Count){throw 'No selected package found. The map inventory is in the temporary output folder.'}
$bytes=(Get-ChildItem -LiteralPath $stage -File -Recurse|Measure-Object -Property Length -Sum).Sum
if($bytes -gt 450MB){throw "Selected package export exceeds 450 MB before compression; files remain at $stage. Do not upload the whole game."}
$out=Join-Path $OutputRoot ('CT-CarRace-397m-Geometry-'+(Get-Date -Format 'yyyyMMdd-HHmmss')+'.zip')
Compress-Archive -Path (Join-Path $stage '*') -DestinationPath $out
if(-not(Test-Path -LiteralPath $out -PathType Leaf)){throw "Export did not create an archive; temporary files remain at $stage"}
Remove-Item -LiteralPath $stage -Recurse -Force
Write-Host "Done: $($found.Count)/$($requested.Count) selected packages. Upload this ZIP privately: $out"
Write-Host 'No game or mod files changed.'
