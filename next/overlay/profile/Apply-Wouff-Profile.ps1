param([string]$GameRoot="")
$ErrorActionPreference='Stop'
if(Get-Process -Name 'ChainedTogether-Win64-Shipping','ChainedTogether' -ErrorAction SilentlyContinue) { throw 'Close the game before switching PAK profiles.' }
if(-not $GameRoot) {$GameRoot=Read-Host 'Paste the ChainedTogether game folder (Steam > Installed Files > Browse)'}
$GameRoot=$GameRoot.Trim('"')
$Win64=Join-Path $GameRoot 'ChainedTogether/Binaries/Win64'
$Paks=Join-Path $GameRoot 'ChainedTogether/Content/Paks'
if(-not(Test-Path (Join-Path $Win64 'ChainedTogether-Win64-Shipping.exe')) -or -not(Test-Path $Paks)) { throw 'Wrong game folder.' }
$req=Join-Path $Win64 'WouffNextProfile.txt'
if(-not(Test-Path $req)) { throw 'Save a profile in Wouff Together first.' }
$raw=(Get-Content -Raw -LiteralPath $req).Trim()
if($raw -notmatch '^[01] [012] [01]$') { throw 'Invalid profile request.' }
$parts=$raw.Split(' ');$race=$parts[0] -eq '1'; $bhop=[int]$parts[1];$unchained=$parts[2] -eq '1'
if($race -and $bhop -ne 0) { throw 'Modified Race is locked until authenticated lobby compatibility is implemented.' }
$manifest=@{
 'race'=@('ChainedTogether-Race-1to4-GPT_P.pak','db6d7a2294ecd401c8eae050cb82ef7773ff2db93d7b014a6397e93aa2776aee');
 'gpt'=@('ChainedTogether-BHop-Strict-Revert-GPT-v03_P.pak','519db5c0eae456cf19394952fdce19d7b55a28163bcb8dfa8c9073a283428cd8');
 'jnkprod'=@('JnkProd-BHop_P.pak','159ab82369962dbcb379bc5e7e2d83b407d473d1efbf32102ecc9bd4bc04767a');
 'unchained'=@('ChainedTogether-Unchained-Private-Practice_P.pak','4257bacebf9bb3e6a7b4869476c122901d038b472bbb2bf20e6f1083497eb113')
}
$selected=@()
if($race){$selected+='race'}
if($bhop -eq 1){$selected+='gpt'}
if($bhop -eq 2){$selected+='jnkprod'}
if($unchained){$selected+='unchained'}
$store=Join-Path $PSScriptRoot 'PakProfiles'
foreach($key in $selected){
  $file=Join-Path $store $manifest[$key][0]
  if(-not(Test-Path -LiteralPath $file) -or (Get-FileHash -LiteralPath $file -Algorithm SHA256).Hash.ToLowerInvariant() -ne $manifest[$key][1]){
    throw "Required approved PAK missing or wrong hash: $file"
  }
}
$managed=Join-Path $Win64 'WouffManagedPaks.json'
$previous=@()
if(Test-Path $managed) {$previous=@(Get-Content -Raw -LiteralPath $managed|ConvertFrom-Json)}
$owned=@{}
foreach($key in $manifest.Keys){ $owned[('Wouff_'+$key+'_P.pak')]=$manifest[$key][1] }
foreach($name in $previous){
  if(-not $owned.ContainsKey($name)){throw 'Invalid managed-file manifest.'}
  $file=Join-Path $Paks $name
  if((Test-Path -LiteralPath $file) -and (Get-FileHash -LiteralPath $file).Hash.ToLowerInvariant() -ne $owned[$name]){throw "Managed file changed externally: $name"}
}
foreach($file in Get-ChildItem -LiteralPath $Paks -Filter '*_P.pak' -File){
  if($previous -contains $file.Name){continue}
  $digest=(Get-FileHash -LiteralPath $file.FullName -Algorithm SHA256).Hash.ToLowerInvariant()
  if($manifest.Values|Where-Object{$_[1] -eq $digest}){throw "Move the existing manually-installed mod out of Paks first: $($file.Name)"}
  if($file.Name -match '(?i)bhop|race|unchained|wouff'){throw "Potential conflicting mod: $($file.Name). Move it out of Paks first."}
}
foreach($key in $selected){
  $name=('Wouff_'+$key+'_P.pak')
  if((Test-Path (Join-Path $Paks $name)) -and $previous -notcontains $name){throw "Refusing to overwrite unmanaged $name"}
}
$backup=Join-Path $Win64 ('WouffProfileBackup-'+[Guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Path $backup|Out-Null
$new=@()
try {
  foreach($name in $previous){$file=Join-Path $Paks $name;if(Test-Path $file){Move-Item -LiteralPath $file -Destination $backup}}
  foreach($key in $selected){
    $name=('Wouff_'+$key+'_P.pak')
    Copy-Item -LiteralPath (Join-Path $store $manifest[$key][0]) -Destination (Join-Path $Paks $name)
    $new+=$name
  }
  ConvertTo-Json -InputObject @($new) | Set-Content -LiteralPath $managed -Encoding UTF8
}catch{
  foreach($name in $new){$file=Join-Path $Paks $name;if(Test-Path $file){Remove-Item -LiteralPath $file}}
  foreach($file in Get-ChildItem -LiteralPath $backup -File){Move-Item -LiteralPath $file.FullName -Destination $Paks}
  throw
}
Write-Host 'Profile staged. Restart the game normally. Use private consenting practice only.'
