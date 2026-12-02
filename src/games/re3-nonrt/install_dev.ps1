param(
    [string]$GameDir = 'C:\Program Files (x86)\Steam\steamapps\common\RE3',
    [switch]$CoreOnly,
    [switch]$WithDevKit
)
$ErrorActionPreference = 'Stop'
$gamePath = (Resolve-Path -LiteralPath $GameDir).Path
$repoPath = (Resolve-Path -LiteralPath (Join-Path $PSScriptRoot '../../..')).Path
if (-not (Test-Path -LiteralPath (Join-Path $gamePath 're3.exe'))) {
    throw 'The target is not the expected RE3 binary directory.'
}
if (-not $CoreOnly -and (Get-Process -Name 're3' -ErrorAction SilentlyContinue)) {
    throw 'Exit RE3 before replacing the permanent HDR loader or DevKit. Use -CoreOnly for live shader updates.'
}
$names = @('renodx-re3-nonrt-core.dll')
if (-not $CoreOnly) { $names += 'renodx-re3-nonrt.addon64' }
if ($WithDevKit) {
    if ($CoreOnly) { throw 'DevKit installation requires a full install with the game closed.' }
    $names += 'renodx-devkit.addon64'
}
foreach ($name in $names) {
    if (-not (Test-Path -LiteralPath (Join-Path $repoPath "build/Debug/$name"))) {
        throw "Build $name before installing."
    }
}
$backupPath = Join-Path $repoPath ('tmp/re3-recovery/dev-install-' + (Get-Date -Format 'yyyyMMdd-HHmmssfff'))
New-Item -ItemType Directory -Path $backupPath -Force | Out-Null
foreach ($name in @('ReShade.ini', 're3_config.ini') + $names) {
    $targetPath = Join-Path $gamePath $name
    if (Test-Path -LiteralPath $targetPath) {
        Copy-Item -LiteralPath $targetPath -Destination (Join-Path $backupPath $name)
    }
}
foreach ($name in $names) {
    $stagedPath = Join-Path $gamePath ($name + '.pending')
    Copy-Item -LiteralPath (Join-Path $repoPath "build/Debug/$name") -Destination $stagedPath
    Move-Item -LiteralPath $stagedPath -Destination (Join-Path $gamePath $name) -Force
    Get-FileHash -LiteralPath (Join-Path $gamePath $name) -Algorithm SHA256
}
if (-not $CoreOnly) {
    $iniPath = Join-Path $gamePath 'ReShade.ini'
    $iniText = Get-Content -LiteralPath $iniPath -Raw
    $sectionMatch = [regex]::Match($iniText, '(?ms)^\[renodx-dev\]\r?\n.*?(?=^\[|\z)')
    $sectionText = $sectionMatch.Value
    if (-not $sectionText) { $sectionText = "[renodx-dev]`r`n" }
    foreach ($entry in @{
        ToolsPath = (Join-Path $repoPath 'bin')
        LivePath = $PSScriptRoot
    }.GetEnumerator()) {
        $pattern = '(?m)^' + [regex]::Escape($entry.Key) + '=.*$'
        if ([regex]::IsMatch($sectionText, $pattern)) {
            $sectionText = [regex]::Replace($sectionText, $pattern, [System.Text.RegularExpressions.MatchEvaluator]{ param($match) "$($entry.Key)=$($entry.Value)" })
        } else {
            $sectionText = $sectionText.TrimEnd() + "`r`n$($entry.Key)=$($entry.Value)`r`n"
        }
    }
    if ($sectionMatch.Success) {
        $iniText = $iniText.Remove($sectionMatch.Index, $sectionMatch.Length).Insert($sectionMatch.Index, $sectionText + "`r`n")
    } else {
        $iniText = $iniText.TrimEnd() + "`r`n`r`n" + $sectionText
    }
    [IO.File]::WriteAllText($iniPath, $iniText, [Text.UTF8Encoding]::new($false))
}
Write-Output "Replaced-file backups: $backupPath"
