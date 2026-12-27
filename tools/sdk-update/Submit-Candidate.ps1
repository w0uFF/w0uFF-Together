param(
  [Parameter(Mandatory=$true)][string]$CandidateDir,
  [string]$WorkRoot=(Join-Path $env:LOCALAPPDATA 'WouffTogether\SDKUpdater')
)
$ErrorActionPreference='Stop'
$branch='dev/sdk-update-pipeline'
$repo='https://github.com/w0uFF/w0uFF-Together.git'
$bundle=(Resolve-Path -LiteralPath $CandidateDir).Path
$zip=Join-Path $bundle 'CppSDK.zip'
$manifest=Join-Path $bundle 'candidate.json'
$py=Get-Command py.exe -ErrorAction SilentlyContinue
if($py){& $py.Source -3 (Join-Path $PSScriptRoot 'sdk_update.py') verify --bundle $bundle}
else{& python.exe (Join-Path $PSScriptRoot 'sdk_update.py') verify --bundle $bundle}
if($LASTEXITCODE -ne 0){throw 'Candidate verification failed; nothing uploaded.'}
if((Get-Item -LiteralPath $zip).Length -gt 90MB){throw 'SDK archive exceeds the Git upload limit.'}
$build=(Get-Content -LiteralPath $manifest -Raw|ConvertFrom-Json).steam_build
Write-Host "Candidate Steam build $build. Uploads generated SDK and manifest to the PUBLIC GitHub development branch only."
Write-Host 'No game executable, original PAK, credentials or other computer data are uploaded.'
if((Read-Host 'Type UPLOAD to start candidate CI') -ne 'UPLOAD'){return}
$git=(Get-Command git.exe -ErrorAction Stop).Source
function Run-Git([string[]]$Arguments){
  & $git @Arguments | Out-Host
  if($LASTEXITCODE -ne 0){throw 'Git failed; candidate files retained locally.'}
}
$checkout=Join-Path $WorkRoot ('ci-'+[guid]::NewGuid().ToString('N'))
Run-Git @('clone','--filter=blob:none','--single-branch','--branch',$branch,$repo,$checkout)
$dest=Join-Path $checkout 'next\sdk-incoming'
New-Item -ItemType Directory -Force -Path $dest|Out-Null
Copy-Item -LiteralPath $zip -Destination (Join-Path $dest 'CppSDK.zip') -Force
Copy-Item -LiteralPath $manifest -Destination (Join-Path $dest 'candidate.json') -Force
# Re-verify the copied bundle after confirmation, before staging or pushing.
if($py){& $py.Source -3 (Join-Path $PSScriptRoot 'sdk_update.py') verify --bundle $dest}
else{& python.exe (Join-Path $PSScriptRoot 'sdk_update.py') verify --bundle $dest}
if($LASTEXITCODE -ne 0){throw 'Copied candidate verification failed; nothing uploaded.'}
if((Get-Content -LiteralPath (Join-Path $dest 'candidate.json') -Raw|ConvertFrom-Json).steam_build -ne $build){throw 'Candidate changed during submission.'}
Run-Git @('-C',$checkout,'add','--','next/sdk-incoming/CppSDK.zip','next/sdk-incoming/candidate.json')
& $git -C $checkout diff --cached --quiet
if($LASTEXITCODE -eq 0){Write-Host 'Candidate already submitted.';return}
if($LASTEXITCODE -ne 1){throw 'Could not inspect staged candidate.'}
Run-Git @('-C',$checkout,'commit','-m',"SDK candidate for Steam build $build")
Run-Git @('-C',$checkout,'push','origin',"HEAD:refs/heads/$branch")
Write-Host "Submitted candidate only. CI: https://github.com/w0uFF/w0uFF-Together/actions"
