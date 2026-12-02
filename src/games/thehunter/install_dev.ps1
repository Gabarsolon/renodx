param(
    [Parameter(Mandatory = $true)][string]$GameDir,
    [switch]$CoreOnly
)
$ErrorActionPreference = 'Stop'
$gamePath = (Resolve-Path -LiteralPath $GameDir).Path
$repoPath = (Resolve-Path -LiteralPath (Join-Path $PSScriptRoot '../../..')).Path
if (-not (Test-Path -LiteralPath (Join-Path $gamePath 'theHunterCotW_F.exe'))) {
    throw 'The target is not the expected theHunter binary directory.'
}
if (-not $CoreOnly -and (Get-Process -Name 'theHunterCotW_F' -ErrorAction SilentlyContinue)) {
    throw 'Exit the game before replacing the permanent HDR loader. Use -CoreOnly for live updates.'
}
$names = @('renodx-thehunter-core.dll')
if (-not $CoreOnly) { $names += 'renodx-thehunter.addon64' }
foreach ($name in $names) {
    if (-not (Test-Path -LiteralPath (Join-Path $repoPath "build/Debug/$name"))) {
        throw "Build $name before installing."
    }
}
$backupPath = Join-Path $repoPath ('tmp/hdr-install-' + (Get-Date -Format 'yyyyMMdd-HHmmssfff'))
New-Item -ItemType Directory -Path $backupPath -Force | Out-Null
foreach ($name in $names) {
    $targetPath = Join-Path $gamePath $name
    if (Test-Path -LiteralPath $targetPath) {
        Copy-Item -LiteralPath $targetPath -Destination (Join-Path $backupPath $name)
    }
    $stagedPath = Join-Path $gamePath ($name + '.pending')
    Copy-Item -LiteralPath (Join-Path $repoPath "build/Debug/$name") -Destination $stagedPath
    Move-Item -LiteralPath $stagedPath -Destination $targetPath -Force
    Get-FileHash -LiteralPath $targetPath -Algorithm SHA256
}
Write-Output "Replaced-file backups: $backupPath"
