@echo off
setlocal
set "WOUFF_WIKI_BAT=%~f0"
powershell.exe -NoProfile -ExecutionPolicy Bypass -Command "$lines=[IO.File]::ReadAllLines($env:WOUFF_WIKI_BAT); $i=[Array]::IndexOf($lines,'# WOUFF_WIKI_POWERSHELL'); if($i -lt 0){throw 'Embedded publisher missing.'}; & ([scriptblock]::Create(($lines[($i+1)..($lines.Length-1)] -join [Environment]::NewLine)))"
set "result=%ERRORLEVEL%"
echo.
pause
exit /b %result%
# WOUFF_WIKI_POWERSHELL
# Publish the pinned player guide to the existing GitHub Wiki.
# Requires Git for Windows and a Git credential helper authorized for this repo.
$ErrorActionPreference = 'Stop'
Set-StrictMode -Version Latest
$Repo = 'https://github.com/w0uFF/w0uFF-Together.git'
$Wiki = 'https://github.com/w0uFF/w0uFF-Together.wiki.git'
$SourceBranch = 'docs/player-wiki'
$SourceCommit = 'f694d87df3a2138048217d7b4bb829020cfb3a71'
$Placeholder = '<!-- WOUFF-WIKI-INITIAL-PAGE -->'
$DefaultHome = 'Welcome to the w0uFF-Together wiki!'
$Pages = @('Home','Installation-and-Updates','Training-and-Flight','Race-and-B-Hop','Ghosts','Speedrun-and-LiveSplit','HUD-Profiles-and-Discord','Troubleshooting','_Sidebar','_Footer')
$Utf8 = New-Object System.Text.UTF8Encoding($false)
$Temp = Join-Path ([System.IO.Path]::GetTempPath()) ('wouff-wiki-' + [Guid]::NewGuid().ToString('N'))
$Source = Join-Path $Temp 'source'
$Target = Join-Path $Temp 'wiki'
$ExitCode = 0

function Invoke-Git {
    & $script:GitPath @args
    if ($LASTEXITCODE -ne 0) { throw "Git failed (exit $LASTEXITCODE)." }
}
function Convert-WikiLinks([string]$Text) {
    $escaped = ($Pages | ForEach-Object { [regex]::Escape($_) }) -join '|'
    return $Text -creplace ('\]\((' + $escaped + ')\.md(?=[#)])'), ']($1'
}
function Normalize([string]$Text) {
    return (($Text -replace '\r\n?', "\n").TrimEnd() + "\n")
}
try {
    $GitCommand = Get-Command git.exe -ErrorAction SilentlyContinue
    if (-not $GitCommand) { throw 'Install Git for Windows and use its Git Credential Manager. Then run this again.' }
    $script:GitPath = $GitCommand.Source
    New-Item -ItemType Directory -Path $Temp | Out-Null

    Write-Host "Publishing only $Wiki"
    Write-Host 'Git may ask you to sign in through its own credential helper.'
    Invoke-Git clone --single-branch --branch $SourceBranch --no-tags $Repo $Source
    if ((Invoke-Git -C $Source remote get-url origin) -cne $Repo) { throw 'Unexpected source repository.' }
    Invoke-Git -C $Source merge-base --is-ancestor $SourceCommit HEAD
    Invoke-Git -C $Source checkout --detach $SourceCommit
    if ((Invoke-Git -C $Source rev-parse HEAD) -cne $SourceCommit) { throw 'Unexpected source revision.' }

    Invoke-Git clone --no-tags $Wiki $Target
    if ((Invoke-Git -C $Target remote get-url origin) -cne $Wiki) { throw 'Unexpected wiki repository.' }
    $Branch = Invoke-Git -C $Target symbolic-ref --short HEAD
    $Base = Invoke-Git -C $Target rev-parse HEAD
    if (-not $Base) { throw 'Create the first Wiki page on GitHub before retrying.' }
    if ((Invoke-Git -C $Target status --porcelain)) { throw 'Unexpected initial wiki changes.' }

    # Inspect all destinations before writing anything. A changed page aborts
    # the complete publication rather than silently overwriting it.
    $Plan = @()
    $ReplaceHome = $false
    $RootFiles = @(Get-ChildItem -LiteralPath $Target -Force)
    foreach ($Page in $Pages) {
        $File = "$Page.md"
        $Src = Join-Path (Join-Path $Source 'docs\wiki') $File
        $Dest = Join-Path $Target $File
        if (-not (Test-Path -LiteralPath $Src -PathType Leaf)) { throw "Missing source: $File" }
        $Body = Normalize (Convert-WikiLinks ([IO.File]::ReadAllText($Src)))
        $Collisions = @($RootFiles | Where-Object { $_.BaseName -ieq $Page -and $_.Name -cne $File })
        if ($Collisions.Count -ne 0) { throw "Existing Wiki filename conflicts with $File; nothing was published." }
        if (Test-Path -LiteralPath $Dest) {
            $Item = Get-Item -LiteralPath $Dest -Force
            if ($Item.PSIsContainer -or ($Item.Attributes -band [IO.FileAttributes]::ReparsePoint)) {
                throw "Unexpected Wiki destination: $File"
            }
            $Current = Normalize ([IO.File]::ReadAllText($Dest))
            if ($Current -ceq $Body) { Write-Host "Unchanged: $File"; continue }
            if ($Page -ceq 'Home' -and ($Current.TrimEnd("`n") -ceq $Placeholder -or $Current.TrimEnd("`n") -ceq $DefaultHome -or $Current.Trim() -ceq '')) {
                $ReplaceHome = $true
            } else {
                throw "Existing Wiki page differs: $File. Review manually; nothing was published."
            }
        }
        $Plan += [PSCustomObject]@{ File = $File; Destination = $Dest; Body = $Body }
    }
    if ($Plan.Count -eq 0) {
        Write-Host 'Already published; no changes necessary.'
    } else {
        Write-Host ''
        Write-Host "New or replaced pages ($($Plan.Count)):"
        $Plan | ForEach-Object { Write-Host "  $($_.File)" }
        if ($ReplaceHome) {
            Write-Host 'The existing Home page contains only the default welcome text or an approved placeholder.'
            $Expected = 'REPLACE HOME AND PUBLISH'
        } else {
            $Expected = 'PUBLISH'
        }
        $Answer = Read-Host "Type $Expected to continue (anything else cancels)"
        if ($Answer -cne $Expected) { throw 'Cancelled. Nothing was published.' }

        foreach ($Entry in $Plan) { [IO.File]::WriteAllText($Entry.Destination, $Entry.Body, $Utf8) }
        $Names = @($Plan | ForEach-Object { $_.File })
        Invoke-Git -C $Target add -- @Names
        # A fresh clone and explicit path add leave unrelated pages untouched.
        $Staged = @(Invoke-Git -C $Target diff --cached --name-only)
        foreach ($Name in $Staged) {
            if ($Names -cnotcontains $Name) { throw "Unexpected staged path: $Name" }
        }
        if ($Staged.Count -eq 0) { throw 'No staged wiki changes.' }
        Invoke-Git -C $Target diff --cached --check
        Invoke-Git -C $Target commit -m 'Publish w0uFF Together player wiki (Public beta.17)'
        # Never force-push. A concurrent Wiki edit must prevent this push.
        if ((Invoke-Git -C $Target rev-parse HEAD~1) -cne $Base) { throw 'Unexpected commit parent.' }
        $Published = Invoke-Git -C $Target rev-parse HEAD
        Invoke-Git -C $Target push $Wiki "HEAD:refs/heads/$Branch"
        $Remote = Invoke-Git -C $Target ls-remote $Wiki "refs/heads/$Branch"
        if (-not $Remote -or (($Remote -split '\s+')[0] -cne $Published)) {
            throw 'Push may have succeeded, but verification could not confirm the remote commit. Check the Wiki.'
        }
        Write-Host "Verified Wiki commit: $Published"
        Write-Host 'https://github.com/w0uFF/w0uFF-Together/wiki'
    }
} catch {
    Write-Host $_.Exception.Message -ForegroundColor Red
    $ExitCode = 1
} finally {
    # Only remove the unique working directory created by this invocation.
    if (Test-Path -LiteralPath $Temp) { Remove-Item -LiteralPath $Temp -Recurse -Force -ErrorAction SilentlyContinue }
}
exit $ExitCode
