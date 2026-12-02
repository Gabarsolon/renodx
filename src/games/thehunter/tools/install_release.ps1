param([Parameter(Mandatory = $true)][string]$GameDir)
$ErrorActionPreference = 'Stop'
if (Get-Process -Name 'theHunterCotW_F' -ErrorAction SilentlyContinue) {
    throw 'Exit the game before replacing the HDR add-on.'
}
$gamePath = (Resolve-Path -LiteralPath $GameDir).Path
if (-not (Test-Path -LiteralPath (Join-Path $gamePath 'theHunterCotW_F.exe'))) {
    throw 'Unexpected target directory.'
}
$repoPath = (Resolve-Path -LiteralPath (Join-Path $PSScriptRoot '../../../..')).Path
$binaryPath = Join-Path $repoPath 'build/release/thehunter/1.0.0/renodx-thehunter.addon64'
if (-not (Test-Path -LiteralPath $binaryPath)) { throw 'Package the release first.' }
$backupPath = Join-Path $repoPath ('tmp/hdr-release-install-' + (Get-Date -Format 'yyyyMMdd-HHmmssfff'))
New-Item -ItemType Directory -Path $backupPath | Out-Null
foreach ($name in @('renodx-thehunter.addon64', 'renodx-thehunter-core.dll', 'ReShade.ini')) {
    $currentPath = Join-Path $gamePath $name
    if (Test-Path -LiteralPath $currentPath) {
        Copy-Item -LiteralPath $currentPath -Destination (Join-Path $backupPath $name)
    }
}
$stagedPath = Join-Path $gamePath 'renodx-thehunter.addon64.pending'
Copy-Item -LiteralPath $binaryPath -Destination $stagedPath
Move-Item -LiteralPath $stagedPath -Destination (Join-Path $gamePath 'renodx-thehunter.addon64') -Force
$corePath = Join-Path $gamePath 'renodx-thehunter-core.dll'
if (Test-Path -LiteralPath $corePath) {
    if ((Get-FileHash -LiteralPath $corePath).Hash -ne (Get-FileHash -LiteralPath (Join-Path $backupPath 'renodx-thehunter-core.dll')).Hash) {
        throw 'Development core backup verification failed.'
    }
    Remove-Item -LiteralPath $corePath
}
if ((Get-FileHash -LiteralPath $binaryPath).Hash -ne (Get-FileHash -LiteralPath (Join-Path $gamePath 'renodx-thehunter.addon64')).Hash) {
    throw 'Installed release hash mismatch.'
}
Write-Output "Standalone HDR release installed. Backups: $backupPath"
