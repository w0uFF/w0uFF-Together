param(
  [string]$GameRoot='',
  [switch]$ForceChooser,
  [switch]$StageOnly,
  [switch]$UseJson,
  [string]$ConfigJson='',
  [switch]$WaitForGameExit,
  [string]$ReadyFile='',
  [switch]$RegisterForRestart,
  [switch]$InstallOnly,
  [switch]$PrepareLaunch,
  [ValidateSet('Public','Dev')][string]$UpdateChannel='Public',
  [string]$UpdateStatus="Update check is available when launching through Steam.",
  [ValidatePattern('^[01] [012] 0 [01]( [01])?$')][string]$DraftChoice,
  [ValidatePattern('^[01] [012] [01]$')][string]$Selection,
  [switch]$RememberChoice,
  [switch]$DisableMod,
  [switch]$ManageMod,
  [string]$SteamWrappedExe='',
  [string[]]$SteamWrappedArguments=@()
)
$ErrorActionPreference='Stop'
if($UseJson -and -not ($StageOnly -or $PrepareLaunch -or $SteamWrappedExe)){throw 'UseJson requires StageOnly, PrepareLaunch or SteamWrappedExe.'}
if($ConfigJson -and -not $UseJson){throw 'ConfigJson requires UseJson.'}
if($UseJson -and ($Selection -or $ForceChooser -or $InstallOnly -or $DisableMod -or $DraftChoice -or $ReadyFile)){throw 'UseJson cannot be combined with a conflicting startup selection.'}
function Test-GameRoot([string]$Root) {
  if(-not $Root){return $false}
  return (Test-Path -LiteralPath (Join-Path $Root 'ChainedTogether/Binaries/Win64/ChainedTogether-Win64-Shipping.exe') -PathType Leaf) -and (Test-Path -LiteralPath (Join-Path $Root 'ChainedTogether/Content/Paks') -PathType Container)
}
function Find-GameRoot {
  $steam=@()
  foreach($key in @('HKCU:\Software\Valve\Steam','HKLM:\SOFTWARE\WOW6432Node\Valve\Steam')){
    try {$v=Get-ItemProperty -LiteralPath $key -ErrorAction Stop;foreach($p in @($v.SteamPath,$v.InstallPath)){if($p){$steam+=$p}}} catch {}
  }
  if(${env:ProgramFiles(x86)}){$steam+=(Join-Path ${env:ProgramFiles(x86)} 'Steam')}
  foreach($install in @($steam|Select-Object -Unique)){
    $libs=@($install)
    $vdf=Join-Path $install 'steamapps/libraryfolders.vdf'
    if(Test-Path -LiteralPath $vdf){
      $raw=Get-Content -LiteralPath $vdf -Raw
      foreach($m in [regex]::Matches($raw,'(?im)^\s*"path"\s+"((?:\\.|[^"])*)"')){
        $libs+=$m.Groups[1].Value.Replace('\\','\')
      }
    }
    foreach($lib in @($libs|Select-Object -Unique)){
      $candidate=Join-Path $lib 'steamapps/common/ChainedTogether'
      if(Test-GameRoot $candidate){return $candidate}
    }
  }
  return ''
}
function Write-AtomicText([string]$Path,[string]$Text){
  $tmp="$Path.tmp.$([guid]::NewGuid().ToString('N'))"
  try {
    [System.IO.File]::WriteAllText($tmp,$Text,[System.Text.UTF8Encoding]::new($false))
    if(Test-Path -LiteralPath $Path){
      $old="$Path.previous.$([guid]::NewGuid().ToString('N'))"
      [System.IO.File]::Replace($tmp,$Path,$old)
      Remove-Item -LiteralPath $old -Force -ErrorAction SilentlyContinue
    }
    else{[System.IO.File]::Move($tmp,$Path)}
  } finally {if(Test-Path -LiteralPath $tmp){Remove-Item -LiteralPath $tmp -Force}}
}
# Same one-byte global preference consumed by the native wrapper and in-game
# Startup settings. Missing is ON; unreadable/linked/invalid fails closed.
function Read-StartupIntroPreference([string]$Path){
  try{
    $attrs=[IO.File]::GetAttributes($Path)
    if($attrs -band ([IO.FileAttributes]::Directory -bor [IO.FileAttributes]::ReparsePoint)){
      return @{valid=$false;value=$false;state='unsafe'}
    }
    $f=[IO.File]::Open($Path,[IO.FileMode]::Open,[IO.FileAccess]::Read,([IO.FileShare]::ReadWrite -bor [IO.FileShare]::Delete))
    try{
      if($f.Length -ne 1){return @{valid=$false;value=$false;state='invalid'}}
      $byte=$f.ReadByte()
      if($f.ReadByte() -ne -1){return @{valid=$false;value=$false;state='invalid'}}
      if($byte -eq 49){return @{valid=$true;value=$true;state='on'}}
      if($byte -eq 48){return @{valid=$true;value=$false;state='off'}}
      return @{valid=$false;value=$false;state='invalid'}
    }finally{$f.Dispose()}
  }catch{
    if($_.Exception -is [IO.FileNotFoundException] -or $_.Exception.InnerException -is [IO.FileNotFoundException]){
      return @{valid=$true;value=$true;state='missing'}
    }
    return @{valid=$false;value=$false;state='unavailable'}
  }
}
function Save-StartupIntroPreference([string]$Path,[bool]$Value,[string]$Expected){
  $before=Read-StartupIntroPreference $Path
  if(-not $before.valid -or $before.state -cne $Expected){throw 'Skip game intro preference changed or is unreadable. Reopen the launcher; existing settings were preserved.'}
  if($before.value -eq $Value){return}
  $tmp="$Path.launcher.$([guid]::NewGuid().ToString('N')).tmp"
  $backup="$tmp.previous"
  try{
    $f=[IO.File]::Open($tmp,[IO.FileMode]::CreateNew,[IO.FileAccess]::Write,[IO.FileShare]::None)
    try{$f.WriteByte($(if($Value){[byte]49}else{[byte]48}));$f.Flush($true)}finally{$f.Dispose()}
    $current=Read-StartupIntroPreference $Path
    if(-not $current.valid -or $current.state -cne $Expected){throw 'Skip game intro preference changed. Nothing overwritten.'}
    if($Expected -eq 'missing'){
      [IO.File]::Move($tmp,$Path) # no overwrite if another process created it
    }else{
      [IO.File]::Replace($tmp,$Path,$backup)
      $previous=Read-StartupIntroPreference $backup
      if(-not $previous.valid -or $previous.state -cne $Expected){
        # Preserve unexpected original bytes. Roll back only our exact new value.
        $now=Read-StartupIntroPreference $Path
        if((($previous.valid -and $previous.state -ne 'missing') -or $previous.state -eq 'invalid') -and $now.valid -and $now.value -eq $Value){
          [IO.File]::Replace($backup,$Path,"$backup.rollback")
        }
        throw 'Skip game intro preference changed during save. Recovery backup retained.'
      }
    }
    $after=Read-StartupIntroPreference $Path
    if(-not $after.valid -or $after.state -eq 'missing' -or $after.value -ne $Value){throw 'Could not verify Skip game intro preference. Recovery backup retained.'}
    if(Test-Path -LiteralPath $backup -PathType Leaf){[IO.File]::Delete($backup)}
  }finally{if(Test-Path -LiteralPath $tmp -PathType Leaf){[IO.File]::Delete($tmp)}}
}
# Read an explicitly requested JSON configuration. Observed runtime metadata
# (including the top-level bhop_patch) is never treated as a launch request.
function Read-LaunchJson([string]$Path){
  $item=Get-Item -LiteralPath $Path -ErrorAction Stop
  if($item.PSIsContainer -or ($item.Attributes -band [IO.FileAttributes]::ReparsePoint) -or $item.Length -gt 2097152){throw 'Unsafe or oversized launch configuration.'}
  $document=Get-Content -LiteralPath $Path -Raw -Encoding UTF8|ConvertFrom-Json
  $j=$document.next_launch
  if($document.schema_version -ne 2 -or $null -eq $j -or $j.mod_enabled -isnot [bool] -or $j.race_enabled -isnot [bool] -or $j.skip_game_intro -isnot [bool] -or $j.bhop_patch -isnot [string] -or $j.bhop_patch -cnotin @('vanilla','gpt','claude') -or $j.update_channel -isnot [string] -or $j.update_channel -cnotin @('Public','Dev')){throw 'Invalid next_launch JSON. No settings changed.'}
  $name=$document.startup_profile
  if($name -isnot [string] -or [string]::IsNullOrWhiteSpace($name)){throw 'Missing startup_profile.'}
  if($name -notin @('Default','Speedrun Training')){
    $found=$false
    foreach($file in @(Get-ChildItem -LiteralPath $item.DirectoryName -Filter '*.json' -File)){
      if($file.FullName -eq $item.FullName -or ($file.Attributes -band [IO.FileAttributes]::ReparsePoint) -or $file.Length -gt 2097152){continue}
      try{$preset=Get-Content -LiteralPath $file.FullName -Raw -Encoding UTF8|ConvertFrom-Json;if($preset.schema_version -eq 1 -and $preset.name -ieq $name){$found=$true;break}}catch{}
    }
    if(-not $found){throw 'The requested preset does not exist in Profiles.'}
  }
  $index=@{'vanilla'=0;'gpt'=1;'claude'=2}[$j.bhop_patch]
  return @{request=('{0} {1} 0' -f [int]$j.race_enabled,$index);remember=$false;enabled=$j.mod_enabled;channel=$j.update_channel;introValue=$j.skip_game_intro}
}
function Get-StartupJsonPath([string]$Win64){
  $base=if($env:rom_modding_root_folder){Join-Path $env:rom_modding_root_folder 'ReturnOfModding'}else{Join-Path $Win64 'ReturnOfModding'}
  return (Join-Path $base 'Profiles/startup.json')
}
function Sync-LaunchJson([string]$Path,[string]$Request,[bool]$Enabled,[bool]$Intro,[string]$Channel){
  # Do not create the profile migration marker before the DLL migrates legacy presets.
  if(-not(Test-Path -LiteralPath $Path -PathType Leaf)){return}
  $item=Get-Item -LiteralPath $Path
  if(($item.Attributes -band [IO.FileAttributes]::ReparsePoint) -or $item.Length -gt 2097152){throw 'Unsafe startup JSON.'}
  $original=Get-Content -LiteralPath $Path -Raw -Encoding UTF8
  $doc=$original|ConvertFrom-Json
  if($doc.schema_version -ne 2){return}
  $parts=$Request.Split(' ')
  $next=[ordered]@{mod_enabled=$Enabled;race_enabled=($parts[0] -eq '1');bhop_patch=@('vanilla','gpt','claude')[[int]$parts[1]];skip_game_intro=$Intro;update_channel=$Channel}
  $doc|Add-Member -NotePropertyName next_launch -NotePropertyValue $next -Force
  if((Get-Content -LiteralPath $Path -Raw -Encoding UTF8) -cne $original){throw 'Startup JSON changed while preparing launch.'}
  Write-AtomicText $Path ($doc|ConvertTo-Json -Depth 20)
}
function Assert-Profile([string]$Request){
  if($Request -notmatch '^[01] [012] [01]$'){throw 'Invalid startup profile request.'}
}
function Normalize-Profile([string]$Request){
  Assert-Profile $Request
  $parts=$Request.Split(' ')
  return ('{0} {1} 0' -f $parts[0],$parts[1])
}
function Get-QuickPreset([string]$Name){
  switch($Name){
    'Vanilla' {return @{enabled=$false;request='0 0 0'}}
    'FullGPT' {return @{enabled=$true;request='1 1 0'}}
    'FullClaude' {return @{enabled=$true;request='1 2 0'}}
    default {throw 'Unknown startup preset.'}
  }
}
function Show-Chooser([string]$Initial,[bool]$ModEnabled){
  Add-Type -AssemblyName System.Windows.Forms
  Add-Type -AssemblyName System.Drawing
  # Give this WinForms window its own Windows taskbar identity, rather
  # than presenting the PowerShell host as the application.
  try{
    if(-not ('WouffLauncherShell' -as [type])){
      Add-Type -TypeDefinition 'using System.Runtime.InteropServices; public static class WouffLauncherShell { [DllImport("shell32.dll", CharSet=CharSet.Unicode)] public static extern int SetCurrentProcessExplicitAppUserModelID(string id); [DllImport("user32.dll")] [return: MarshalAs(UnmanagedType.Bool)] public static extern bool SetForegroundWindow(System.IntPtr hWnd); }'
    }
    [void][WouffLauncherShell]::SetCurrentProcessExplicitAppUserModelID('w0uFF.Together.Startup')
  }catch{}
  [System.Windows.Forms.Application]::EnableVisualStyles()
  $form=[Windows.Forms.Form]::new()
  $gameIcon=$null
  foreach($iconExe in @((Join-Path $GameRoot 'ChainedTogether.exe'),(Join-Path $GameRoot 'ChainedTogether/Binaries/Win64/ChainedTogether-Win64-Shipping.exe'))){
    if(-not(Test-Path -LiteralPath $iconExe -PathType Leaf)){continue}
    try{$gameIcon=[Drawing.Icon]::ExtractAssociatedIcon($iconExe);if($gameIcon){$form.Icon=$gameIcon;break}}catch{}
  }
  $form.Text='w0uFF Together | Startup Profile';$form.StartPosition='CenterScreen'
  $form.ClientSize=[Drawing.Size]::new(520,517);$form.FormBorderStyle='FixedDialog';$form.MaximizeBox=$false;$form.MinimizeBox=$false
  $form.BackColor=[Drawing.Color]::FromArgb(24,28,40);$form.ForeColor=[Drawing.Color]::White
  $font=[Drawing.Font]::new('Segoe UI',11);$form.Font=$font
  function Place($ctrl,[int]$x,[int]$y,[int]$w,[int]$h){$ctrl.SetBounds($x,$y,$w,$h);$form.Controls.Add($ctrl)}
  $heading=[Windows.Forms.Label]::new();$heading.Text='PRACTICE STUDIO';$heading.Font=[Drawing.Font]::new('Segoe UI',22,[Drawing.FontStyle]::Bold);Place $heading 22 17 476 42
  $hint=[Windows.Forms.Label]::new();$hint.Text='Choose how Chained Together starts.';Place $hint 24 65 470 28
  $vanilla=[Windows.Forms.Button]::new();$vanilla.Text='Vanilla (all off)';$vanilla.BackColor=[Drawing.Color]::FromArgb(50,56,74);$vanilla.ForeColor=[Drawing.Color]::White;Place $vanilla 24 96 144 32
  $fullGpt=[Windows.Forms.Button]::new();$fullGpt.Text='Full (GPT B-Hop)';$fullGpt.BackColor=[Drawing.Color]::FromArgb(50,56,74);$fullGpt.ForeColor=[Drawing.Color]::White;Place $fullGpt 174 96 150 32
  $fullClaude=[Windows.Forms.Button]::new();$fullClaude.Text='Full (Claude B-Hop)';$fullClaude.BackColor=[Drawing.Color]::FromArgb(50,56,74);$fullClaude.ForeColor=[Drawing.Color]::White;Place $fullClaude 330 96 164 32
  $mod=[Windows.Forms.CheckBox]::new();$mod.Text='Enable Wouff Together (DLL)';$mod.Checked=$ModEnabled;Place $mod 24 138 260 30
  $introState=Read-StartupIntroPreference (Join-Path $Win64 'WouffSkipIntro.txt')
  $intro=[Windows.Forms.CheckBox]::new();$intro.Text='Skip game intro';$intro.Checked=$introState.value;Place $intro 288 138 206 30
  if($PrepareLaunch -and $DraftChoice -match '^[01] [012] 0 [01] ([01])$' -and $introState.valid){$intro.Checked=$Matches[1] -eq '1'}
  $introTip=[Windows.Forms.ToolTip]::new()
  $label=[Windows.Forms.Label]::new();$label.Text='B-Hop Profile';Place $label 24 190 470 25
  $select=[Windows.Forms.ComboBox]::new();$select.DropDownStyle='DropDownList';[void]$select.Items.AddRange(@('Vanilla (off)','GPT - Strict Revert','JnkProd (Claude)'));Place $select 24 218 470 32
  $race=[Windows.Forms.CheckBox]::new();$race.Text='Unlock Race 1-4';Place $race 24 264 470 30
  $note=[Windows.Forms.Label]::new();$note.Text='';$note.Font=[Drawing.Font]::new('Segoe UI',10);$note.ForeColor=[Drawing.Color]::LightGray;Place $note 24 304 470 28
  $play=[Windows.Forms.Button]::new();$play.Text='Play';$play.DialogResult=[Windows.Forms.DialogResult]::OK;$play.BackColor=[Drawing.Color]::FromArgb(99,73,170);$play.ForeColor=[Drawing.Color]::White;Place $play 370 468 124 35
  $cancel=[Windows.Forms.Button]::new();$cancel.Text='Cancel';$cancel.DialogResult=[Windows.Forms.DialogResult]::Cancel;$cancel.ForeColor=[Drawing.Color]::White;$cancel.BackColor=[Drawing.Color]::FromArgb(50,56,74);Place $cancel 236 468 124 35
  $versionLabel=[Windows.Forms.Label]::new();$versionLabel.Text=$UpdateStatus;$versionLabel.Font=[Drawing.Font]::new('Segoe UI',9);$versionLabel.ForeColor=[Drawing.Color]::LightGray;Place $versionLabel 24 338 470 59
  $channelLabel=[Windows.Forms.Label]::new();$channelLabel.Text='Update channel';Place $channelLabel 24 399 180 24
  $channel=[Windows.Forms.ComboBox]::new();$channel.DropDownStyle='DropDownList'
  [void]$channel.Items.AddRange(@('Public (validated)','Dev (test builds)'));$channel.SelectedIndex=if($UpdateChannel -eq 'Dev'){1}else{0}
  $channel.Enabled=[bool]$PrepareLaunch;Place $channel 207 394 287 30
  $channelHint=[Windows.Forms.Label]::new();$channelHint.Text='Dev may be unstable. Switching channels never forces a downgrade.'
  $channelHint.Font=[Drawing.Font]::new('Segoe UI',9);$channelHint.ForeColor=[Drawing.Color]::LightGray;Place $channelHint 24 430 470 24
  $check=[Windows.Forms.Button]::new();$check.Text='Check for updates';$check.DialogResult=[Windows.Forms.DialogResult]::Retry;$check.BackColor=[Drawing.Color]::FromArgb(50,56,74);$check.ForeColor=[Drawing.Color]::White;$check.Enabled=[bool]$PrepareLaunch;Place $check 24 468 201 35
  $form.AcceptButton=$play;$form.CancelButton=$cancel
  $parts=$Initial.Split(' ');$select.SelectedIndex=[int]$parts[1];$race.Checked=$parts[0] -eq '1'
  $updateStatus={
    $select.Enabled=$true;$race.Enabled=$channel.SelectedIndex -eq 1
    if(-not $race.Enabled){$race.Checked=$false}
    $race.Text=if($race.Enabled){'Unlock Race 1-4'}else{'Race mods (Dev only)'}
    $intro.Enabled=$mod.Checked -and $introState.valid
    $introReason=if(-not $introState.valid){'Skip intro preference unavailable'}elseif(-not $mod.Checked){'DLL off: original intro'}else{''}
    $introTip.SetToolTip($intro,$introReason);$introTip.SetToolTip($mod,$introReason)
    $dllText=if($mod.Checked){'ON'}else{'OFF'}
    $raceText=if($race.Checked){'ON'}else{'OFF'}
    $note.Text="DLL $dllText | Race $raceText | B-Hop $($select.SelectedItem)"
    $note.ForeColor=if($mod.Checked -or $race.Checked -or $select.SelectedIndex -ne 0){[Drawing.Color]::PaleGreen}else{[Drawing.Color]::LightGray}
  }.GetNewClosure()
  $mod.Add_CheckedChanged($updateStatus)
  $race.Add_CheckedChanged($updateStatus)
  $select.Add_SelectedIndexChanged($updateStatus)
  $channel.Add_SelectedIndexChanged($updateStatus)
  $vanillaPreset=Get-QuickPreset 'Vanilla';$gptPreset=Get-QuickPreset 'FullGPT';$claudePreset=Get-QuickPreset 'FullClaude'
  $vanilla.Add_Click({$mod.Checked=$vanillaPreset.enabled;$p=$vanillaPreset.request.Split(' ');$race.Checked=$p[0] -eq '1';$select.SelectedIndex=[int]$p[1]}.GetNewClosure())
  $fullGpt.Add_Click({$mod.Checked=$gptPreset.enabled;$p=$gptPreset.request.Split(' ');$race.Checked=$p[0] -eq '1';$select.SelectedIndex=[int]$p[1]}.GetNewClosure())
  $fullClaude.Add_Click({$mod.Checked=$claudePreset.enabled;$p=$claudePreset.request.Split(' ');$race.Checked=$p[0] -eq '1';$select.SelectedIndex=[int]$p[1]}.GetNewClosure())
  & $updateStatus
  # The wrapper may reopen this dialog behind Steam after checking or updating.
  # Briefly lift it once, then release TopMost; never steal focus repeatedly.
  $form.TopMost=$true
  $frontTimer=[Windows.Forms.Timer]::new();$frontTimer.Interval=1200
  $frontTimer.Add_Tick({$frontTimer.Stop();$form.TopMost=$false}.GetNewClosure())
  $form.Add_Shown({
    try{$form.BringToFront();$form.Activate();[void][WouffLauncherShell]::SetForegroundWindow($form.Handle)}catch{}
    finally{$frontTimer.Start()}
  }.GetNewClosure())
  try {
    $result=$form.ShowDialog()
    if($result -eq [Windows.Forms.DialogResult]::Retry -and $PrepareLaunch){
      return @{request=('{0} {1} 0' -f [int]$race.Checked,$select.SelectedIndex);remember=$false;enabled=$mod.Checked;update=$true;channel=$(if($channel.SelectedIndex -eq 1){'Dev'}else{'Public'});introChanged=($introState.valid -and $intro.Checked -ne $introState.value);introValue=[bool]$intro.Checked;introExpected=$introState.state}
    }
    if($result -ne [Windows.Forms.DialogResult]::OK){return $null}
    return @{request=('{0} {1} 0' -f [int]$race.Checked,$select.SelectedIndex);remember=$false;enabled=$mod.Checked;channel=$(if($channel.SelectedIndex -eq 1){'Dev'}else{'Public'});introChanged=($introState.valid -and $intro.Checked -ne $introState.value);introValue=[bool]$intro.Checked;introExpected=$introState.state}
  }finally{$frontTimer.Stop();$frontTimer.Dispose();$introTip.Dispose();$note.Font.Dispose();$versionLabel.Font.Dispose();$channelHint.Font.Dispose();$form.Dispose();$font.Dispose();if($gameIcon){$gameIcon.Dispose()}}
}

if(-not $GameRoot){$GameRoot=Find-GameRoot}
if(-not(Test-GameRoot $GameRoot)){
  if($StageOnly -or $Selection -or $UseJson){throw 'Valid game root required.'}
  Add-Type -AssemblyName System.Windows.Forms
  $dialog=[Windows.Forms.FolderBrowserDialog]::new();$dialog.Description='Select ChainedTogether game folder (Steam > Installed Files > Browse)'
  try{if($dialog.ShowDialog() -ne [Windows.Forms.DialogResult]::OK){return};$GameRoot=$dialog.SelectedPath}finally{$dialog.Dispose()}
}
if(-not(Test-GameRoot $GameRoot)){throw 'Invalid game folder.'}
$GameRoot=[IO.Path]::GetFullPath($GameRoot)
$Win64=Join-Path $GameRoot 'ChainedTogether/Binaries/Win64'
$exeFull=''
if($SteamWrappedExe){
  $exeFull=[IO.Path]::GetFullPath($SteamWrappedExe)
  $allowed=@((Join-Path $GameRoot 'ChainedTogether.exe'),(Join-Path $Win64 'ChainedTogether-Win64-Shipping.exe'))
  if($allowed -notcontains $exeFull -or -not(Test-Path -LiteralPath $exeFull -PathType Leaf)){throw 'Steam wrapper supplied an unexpected executable. No PAKs changed.'}
}
function Get-FileDigest([string]$Path){
  $stream=[IO.File]::OpenRead($Path);$sha=[Security.Cryptography.SHA256]::Create()
  try{return ([BitConverter]::ToString($sha.ComputeHash($stream))).Replace('-','').ToLowerInvariant()}finally{$sha.Dispose();$stream.Dispose()}
}
function Register-Launcher([string]$Win64){
  # Dedicated, versioned directory, never overwrite existing unknown files.
  $destination=Join-Path $Win64 'WouffProfileLauncher/v3'
  $source=[IO.Path]::GetFullPath($PSScriptRoot)
  if([IO.Path]::GetFullPath($destination) -ieq $source){return}
  $files=@('Start-Wouff-Profile.ps1','Start-Wouff-Profile.bat','Apply-Wouff-Profile.ps1',
    'PakProfiles/ChainedTogether-Race-1to4-GPT_P.pak','PakProfiles/ChainedTogether-BHop-Strict-Revert-GPT-v03_P.pak',
    'PakProfiles/JnkProd-BHop_P.pak')
  $digests=@{}
  foreach($name in $files){
    $path=Join-Path $source $name
    if(-not(Test-Path -LiteralPath $path -PathType Leaf)){throw "Launcher registration needs the entire extracted kit: $name"}
    $digests[$name]=Get-FileDigest $path
  }
  $parent=Split-Path -Parent $destination
  if(Test-Path -LiteralPath $parent){
    if((Get-Item -LiteralPath $parent).Attributes -band [IO.FileAttributes]::ReparsePoint){throw 'Launcher registration folder is a reparse point.'}
  }
  if(Test-Path -LiteralPath $destination){
    if((Get-Item -LiteralPath $destination).Attributes -band [IO.FileAttributes]::ReparsePoint){throw 'Launcher version folder is a reparse point.'}
    foreach($name in $files){
      $path=Join-Path $destination $name
      if(-not(Test-Path -LiteralPath $path -PathType Leaf) -or ((Get-Item -LiteralPath $path).Attributes -band [IO.FileAttributes]::ReparsePoint)){
        throw "Existing launcher file is missing or unsafe: $name"
      }
      $current=Get-FileDigest $path
      if($current -eq $digests[$name]){continue}
      $previous=@{
        'Start-Wouff-Profile.ps1'=@('2486257fbf3802c75541345a926596050067bba73dc1dbc736f7fab890f92fa6','68e73d3cec750af26ca7d74fa4619c3021a9081050d94e07129b423054362cf4','df0e78ef01e2d201d4906c650103ddac060f314868a5d86c0153cbe742661529','0f7b7c9e6203edb5b5bac525eed0c9a2f300088769b949b1d00786913c3a2256','11a91e415bf6c883728169c73fae1e0a033d05087f1f2fea50262bc32c1b8dc7','8b38c4f371b978c9d4d88e607707914507fec51f5305748577a24be33446cb51','7a2fd4b7587d3dcb7ac2cf7ebe74dfd92a88cd07240aa075ff4e484451b25de4','b6ce7ba04679fc2e9807a921086d7b75aacefa46e325bee07726094bd44556a4','75172786a211827fed3bb81363e2c1a4fd6669ff32e5ffd09dc333eaf2828a51','8ed6e38f746f44cb22e7aa624387e51b46ed25344ac9c818cc4fadd8288a1400','19cd04ca0bc462d7b1057a2a71dee3c02f542a3f1a4cdfc032eefc6f2205499c','100069bf4f3edf1edda7bff8f2f57d0b59e59a351ff38dc1cf603cc8c14cb638','d9e4e178ad09e3b3a5dba9e6e3ede52f073547cb816697d082180dd66db0628d','41bf4005943c30c1786ef5d03a2058a8e0d439dd05d367c4c7b1a4bf3a0611e7')
        'Apply-Wouff-Profile.ps1'=@('90542f424dbad23d58ab880ed718f2270a2ac0a9303eeec248e2713941f1a157','9aedb58ed937bb99a5bce9a65c5f5a291d40bdb266b156d1e7e0d4a34db80e7e')
      }
      if(-not $previous.ContainsKey($name) -or $previous[$name] -notcontains $current){throw "Existing launcher differs: $name. Nothing overwritten."}
    }
    # Preflight succeeded for every file. Migrate only known legacy scripts,
    # atomically and with rollback of any earlier replacement.
    $changed=@()
    try{
      foreach($name in $files){
        $path=Join-Path $destination $name
        if((Get-FileDigest $path) -eq $digests[$name]){continue}
        $tmp="$path.upgrade.$([guid]::NewGuid().ToString('N')).tmp"
        $bak="$path.preupgrade.$([guid]::NewGuid().ToString('N')).bak"
        try{
          Copy-Item -LiteralPath (Join-Path $source $name) -Destination $tmp
          if((Get-FileDigest $tmp) -ne $digests[$name]){throw "Upgrade verification failed: $name"}
          [IO.File]::Replace($tmp,$path,$bak)
          $changed+=@(@{path=$path;backup=$bak})
        }finally{if(Test-Path -LiteralPath $tmp){Remove-Item -LiteralPath $tmp -Force}}
      }
    }catch{
      foreach($item in $changed){if(Test-Path -LiteralPath $item.backup){[IO.File]::Replace($item.backup,$item.path,$null)}}
      throw
    }
    Write-Host 'PROFILE_LAUNCHER_REGISTERED (verified upgrade)'
    return
  }
  New-Item -ItemType Directory -Force $parent|Out-Null
  $stage=Join-Path $parent ('v3-staging-'+[guid]::NewGuid().ToString('N'))
  try{
    New-Item -ItemType Directory -Force (Join-Path $stage 'PakProfiles')|Out-Null
    foreach($name in $files){
      $path=Join-Path $stage $name
      Copy-Item -LiteralPath (Join-Path $source $name) -Destination $path
      if((Get-FileDigest $path) -ne $digests[$name]){throw "Launcher staging failed: $name"}
    }
    [IO.Directory]::Move($stage,$destination)
  }finally{if(Test-Path -LiteralPath $stage){Remove-Item -LiteralPath $stage -Recurse -Force}}
  Write-Host 'PROFILE_LAUNCHER_REGISTERED'
}
# Validate the private owner's exact PAK files before registering or requesting a game close.
function Assert-ApprovedAssets {
  $digests=@{
    'ChainedTogether-Race-1to4-GPT_P.pak'='db6d7a2294ecd401c8eae050cb82ef7773ff2db93d7b014a6397e93aa2776aee';
    'ChainedTogether-BHop-Strict-Revert-GPT-v03_P.pak'='519db5c0eae456cf19394952fdce19d7b55a28163bcb8dfa8c9073a283428cd8';
    'JnkProd-BHop_P.pak'='159ab82369962dbcb379bc5e7e2d83b407d473d1efbf32102ecc9bd4bc04767a'
  }
  foreach($name in $digests.Keys){
    $path=Join-Path (Join-Path $PSScriptRoot 'PakProfiles') $name
    if(-not(Test-Path -LiteralPath $path -PathType Leaf) -or (Get-FileDigest $path) -ne $digests[$name]){throw "Missing or altered profile asset: $name. Reinstall the private profile kit."}
  }
}
if($InstallOnly){Assert-ApprovedAssets;Register-Launcher $Win64;Write-Host 'Profile support installed. Launch Chained Together normally.';return}
if($ReadyFile){Assert-ApprovedAssets}

# A native restart must prove this exact PowerShell script actually started before
# the DLL closes the game. Only accept its empty Windows temporary-file ticket.
if($ReadyFile){
  if(-not $WaitForGameExit -or (-not $ForceChooser -and -not $StageOnly)){throw 'Invalid restart handoff.'}
  $ticket=[IO.Path]::GetFullPath($ReadyFile)
  $separators=[char[]]@([char]92,[char]47)
  $temp=[IO.Path]::GetFullPath([IO.Path]::GetTempPath()).TrimEnd($separators)
  if((Split-Path -Parent $ticket).TrimEnd($separators) -ine $temp -or [IO.Path]::GetFileName($ticket) -notmatch '^WPF[0-9A-Fa-f]{4}\.tmp$' -or -not(Test-Path -LiteralPath $ticket -PathType Leaf)){throw 'Invalid restart ticket.'}
  $item=Get-Item -LiteralPath $ticket
  if(($item.Attributes -band [IO.FileAttributes]::ReparsePoint) -or $item.Length -ne 0){throw 'Restart ticket is not a new local file.'}
  [IO.File]::WriteAllText($ticket,"READY:$PID")
  $deadline=[Diagnostics.Stopwatch]::StartNew()
  $approved=$false
  try{
    while($deadline.Elapsed.TotalSeconds -lt 12){
      if(-not(Test-Path -LiteralPath $ticket -PathType Leaf)){break}
      try{if([IO.File]::ReadAllText($ticket) -ceq "GO:$PID"){$approved=$true;break}}catch [IO.IOException]{}
      Start-Sleep -Milliseconds 100
    }
  }finally{if(Test-Path -LiteralPath $ticket -PathType Leaf){Remove-Item -LiteralPath $ticket -Force}}
  if(-not $approved){throw 'Restart was not acknowledged; the profile was not changed.'}
}
# A restart request waits for the genuine game to close; it never terminates processes.
$clock=[Diagnostics.Stopwatch]::StartNew()
while(Get-Process -Name 'ChainedTogether-Win64-Shipping','ChainedTogether' -ErrorAction SilentlyContinue){
  if(-not $WaitForGameExit){throw 'Close Chained Together before applying a startup PAK profile.'}
  if($clock.Elapsed.TotalSeconds -ge 120){throw 'The game is still open. No PAKs changed; close it and run the launcher again.'}
  Start-Sleep -Milliseconds 250
}
$reqPath=Join-Path $Win64 'WouffNextProfile.txt'
$settingsPath=Join-Path $Win64 'WouffLauncherSettings.json'
$saved=$null
if(Test-Path -LiteralPath $settingsPath){try{$candidate=Get-Content -Raw -LiteralPath $settingsPath|ConvertFrom-Json;if($candidate.version -in @(1,2) -and $candidate.remember -is [bool]){$candidate.request=Normalize-Profile $candidate.request;if($candidate.version -eq 1){$candidate|Add-Member -NotePropertyName enabled -NotePropertyValue $true;$candidate.remember=$false};if($candidate.enabled -is [bool]){$candidate.remember=$false;$saved=$candidate}}}catch{Write-Warning 'Saved launcher preference is invalid; chooser will be displayed.'}}
$requested='0 0 0'
if($saved -and -not $saved.enabled){$requested=$saved.request}
elseif(Test-Path -LiteralPath $reqPath){try{$r=(Get-Content -Raw -LiteralPath $reqPath).Trim();$requested=Normalize-Profile $r}catch{Write-Warning 'Pending request is invalid; safe default is Vanilla.'}}
elseif($saved){$requested=$saved.request}
$chooserRequest=Join-Path $Win64 'WouffShowProfileChooser.txt'
$showNext=Test-Path -LiteralPath $chooserRequest -PathType Leaf
$choice=$null
# Non-interactive staging inherits the installed channel unless explicitly set.
if(-not $PSBoundParameters.ContainsKey('UpdateChannel')){
  $channelMarker=Join-Path $Win64 'WouffProfileLauncher/v3/UpdateChannel.txt'
  if(Test-Path -LiteralPath $channelMarker -PathType Leaf){
    $item=Get-Item -LiteralPath $channelMarker
    if(-not ($item.Attributes -band [IO.FileAttributes]::ReparsePoint) -and $item.Length -le 16){
      $value=(Get-Content -LiteralPath $channelMarker -Raw).Trim()
      if($value -ceq 'Dev'){$UpdateChannel='Dev'}
    }
  }
}
$jsonPath=Get-StartupJsonPath $Win64
if($UseJson){
  if($ConfigJson){
    $explicit=[IO.Path]::GetFullPath($ConfigJson)
    if($explicit -ine [IO.Path]::GetFullPath($jsonPath)){throw 'ConfigJson must point to the active Profiles/startup.json.'}
  }
  $choice=Read-LaunchJson $jsonPath
  $channelPath=Join-Path $PSScriptRoot 'UpdateChannel.txt'
  if(Test-Path -LiteralPath $channelPath){$channelItem=Get-Item -LiteralPath $channelPath;if($channelItem.PSIsContainer -or ($channelItem.Attributes -band [IO.FileAttributes]::ReparsePoint)){throw 'Unsafe update channel setting.'}}
  $introState=Read-StartupIntroPreference (Join-Path $Win64 'WouffSkipIntro.txt')
  if(-not $introState.valid){throw 'Skip game intro preference is unreadable. No settings changed.'}
  $choice.introChanged=($choice.introValue -ne $introState.value)
  $choice.introExpected=$introState.state
}
elseif($Selection){$choice=@{request=(Normalize-Profile $Selection);remember=$false;enabled=(-not $DisableMod)}}
elseif($StageOnly){throw 'StageOnly requires an explicit selection.'}
else{
  $enabled=[bool](-not $saved -or $saved.enabled)
  if($PrepareLaunch -and $DraftChoice){$requested=$DraftChoice.Substring(0,5);$enabled=$DraftChoice.Split(' ')[3] -eq '1'}
  $choice=Show-Chooser $requested $enabled
  if($null -eq $choice){if($PrepareLaunch){exit 3};return}
  if($PrepareLaunch){
    # Persist only a deliberate Play/Check selection and do not touch unknown links.
    $channelPath=Join-Path $PSScriptRoot 'UpdateChannel.txt'
    if(Test-Path -LiteralPath $channelPath){
      $item=Get-Item -LiteralPath $channelPath
      if($item.PSIsContainer -or ($item.Attributes -band [IO.FileAttributes]::ReparsePoint)){throw 'Unsafe update channel setting.'}
    }
    if($choice.channel -notin @('Public','Dev')){throw 'Invalid update channel.'}
    Write-AtomicText $channelPath $choice.channel
  }
  if($PrepareLaunch -and $choice.update){
    $draft="WOUFF_UPDATE_DRAFT {0} {1}" -f $choice.request,[int]$choice.enabled
    if($choice.introChanged){$draft+=" "+[int][bool]$choice.introValue}
    Write-Output $draft;exit 4
  }
}
Assert-Profile $choice.request
# The DLL, Race Unlock and B-Hop PAK choice are independent.
$effectiveChannel=if($choice.channel){$choice.channel}else{$UpdateChannel}
if($effectiveChannel -cne 'Dev'){$choice.request='0'+$choice.request.Substring(1)}
$effectiveRequest=$choice.request
if($RegisterForRestart){Register-Launcher $Win64}
$previousRequest=$null
if(Test-Path -LiteralPath $reqPath){$previousRequest=Get-Content -Raw -LiteralPath $reqPath}
# The installed DLL is independent of the PAKs. Move only known Wouff
# binaries to a non-DLL filename; never delete or displace an unknown proxy.
$activeDll=Join-Path $Win64 'd3d12.dll'
$inactiveDll=Join-Path $Win64 'WouffDisabledD3D12.bin'
$dllMarker=Join-Path $Win64 'WouffInstalledDll.sha256'
$knownDlls=@('8cd5b00f32632aa0da47f721ee58bd54f259de00305826c12589b8aacf3f8fdc','2a2d85e9dbbf80593f4c54aa8a34a206d7cf4ea586a1f021e18dc6676d1f2d9c')
function Assert-OwnedDll([string]$Path){
  if(-not(Test-Path -LiteralPath $Path -PathType Leaf) -or ((Get-Item -LiteralPath $Path).Attributes -band [IO.FileAttributes]::ReparsePoint)){throw "Not a regular mod DLL: $Path"}
  $hash=Get-FileDigest $Path
  $marker=if(Test-Path -LiteralPath $dllMarker -PathType Leaf){(Get-Content -Raw -LiteralPath $dllMarker).Trim().ToLowerInvariant()}else{''}
  if($hash -ne $marker -and $knownDlls -notcontains $hash){throw 'Unknown DLL. Reinstall Wouff Together before switching Mod On/Off.'}
}
$moveFrom='';$moveTo='';$oldInactiveBackup=''
$manage=$UseJson -or $PrepareLaunch -or $ManageMod -or $DisableMod -or (-not $StageOnly)
try{
  if($manage){
    if(Test-Path -LiteralPath $activeDll){Assert-OwnedDll $activeDll}
    if(Test-Path -LiteralPath $inactiveDll){Assert-OwnedDll $inactiveDll}
    if($choice.enabled -and -not(Test-Path -LiteralPath $activeDll)){
      if(-not(Test-Path -LiteralPath $inactiveDll)){throw 'Mod DLL missing. Run the Wouff Together installer first.'}
      [IO.File]::Move($inactiveDll,$activeDll);$moveFrom=$inactiveDll;$moveTo=$activeDll
    }elseif(-not $choice.enabled -and (Test-Path -LiteralPath $activeDll)){
      if(Test-Path -LiteralPath $inactiveDll){
        $oldInactiveBackup="$inactiveDll.previous.$([guid]::NewGuid().ToString('N')).bak"
        [IO.File]::Move($inactiveDll,$oldInactiveBackup)
      }
      [IO.File]::Move($activeDll,$inactiveDll);$moveFrom=$activeDll;$moveTo=$inactiveDll
    }
  }
  Write-AtomicText $reqPath ($effectiveRequest+[Environment]::NewLine)
  & (Join-Path $PSScriptRoot 'Apply-Wouff-Profile.ps1') -GameRoot $GameRoot -UpdateChannel $effectiveChannel
}catch{
  if($moveTo -and (Test-Path -LiteralPath $moveTo) -and -not(Test-Path -LiteralPath $moveFrom)){[IO.File]::Move($moveTo,$moveFrom)}
  if($oldInactiveBackup -and (Test-Path -LiteralPath $oldInactiveBackup) -and -not(Test-Path -LiteralPath $inactiveDll)){[IO.File]::Move($oldInactiveBackup,$inactiveDll)}
  if($null -ne $previousRequest){Write-AtomicText $reqPath $previousRequest}
  elseif(Test-Path -LiteralPath $reqPath){Remove-Item -LiteralPath $reqPath -Force}
  throw
}
if(($UseJson -or $choice.enabled) -and $choice.introChanged){
  Save-StartupIntroPreference (Join-Path $Win64 'WouffSkipIntro.txt') ([bool]$choice.introValue) $choice.introExpected
}
Write-AtomicText $settingsPath (@{version=2;request=$choice.request;remember=$false;enabled=[bool]$choice.enabled}|ConvertTo-Json)
if($UseJson){
  $channelPath=Join-Path $PSScriptRoot 'UpdateChannel.txt'
  if(Test-Path -LiteralPath $channelPath){$channelItem=Get-Item -LiteralPath $channelPath;if($channelItem.PSIsContainer -or ($channelItem.Attributes -band [IO.FileAttributes]::ReparsePoint)){throw 'Unsafe update channel setting.'}}
  Write-AtomicText $channelPath $choice.channel
}
# Keep launcher selections visible in the same JSON that stores the startup preset.
$effectiveIntro=Read-StartupIntroPreference (Join-Path $Win64 'WouffSkipIntro.txt')
$channelPath=Join-Path $PSScriptRoot 'UpdateChannel.txt'

if($effectiveIntro.valid -and $effectiveChannel -cin @('Public','Dev')){
  try{Sync-LaunchJson $jsonPath $choice.request (Test-Path -LiteralPath $activeDll -PathType Leaf) $effectiveIntro.value $effectiveChannel}catch{if($UseJson){throw};Write-Warning 'Could not refresh launch JSON; existing profile metadata preserved.'}
}
Write-Host "PROFILE_LAUNCHER_STAGED $($choice.request) remember=$($choice.remember)"
if($showNext -and -not $Selection -and -not $UseJson){Remove-Item -LiteralPath $chooserRequest -Force}
if($StageOnly -or $PrepareLaunch){return}
if($exeFull){
  # Reuse the installed native launcher for prepared launches, including intro recovery.
  $native=Join-Path $Win64 'WouffProfileLauncher/v3/WouffSteamLauncher.exe'
  if(-not(Test-Path -LiteralPath $native -PathType Leaf)){throw 'Install the Wouff Together launcher before direct launch.'}
  function Quote-NativeArgument([string]$value){
    $b=[Text.StringBuilder]::new();[void]$b.Append('"');$slashes=0
    foreach($ch in $value.ToCharArray()){
      if($ch -eq '\'){$slashes++;continue}
      if($ch -eq '"'){[void]$b.Append('\',($slashes*2+1));[void]$b.Append('"');$slashes=0;continue}
      [void]$b.Append('\',$slashes);$slashes=0;[void]$b.Append($ch)
    }
    [void]$b.Append('\',($slashes*2));[void]$b.Append('"');return $b.ToString()
  }
  $nativeArgs=@('--launch-prepared',(Quote-NativeArgument $exeFull))
  foreach($arg in $SteamWrappedArguments){$nativeArgs+=Quote-NativeArgument $arg}
  $process=Start-Process -FilePath $native -ArgumentList ($nativeArgs -join ' ') -Wait -PassThru
  if($process.ExitCode -ne 0){throw 'Prepared launch did not complete successfully.'}
}else{
  # Direct launcher shortcut uses the official Steam game entry.
  Start-Process 'steam://run/2567870//-dx12'
}
