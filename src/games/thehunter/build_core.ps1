param()
$ErrorActionPreference = 'Stop'
$repoPath = (Resolve-Path -LiteralPath (Join-Path $PSScriptRoot '../../..')).Path
$vswherePath = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio/Installer/vswhere.exe'
$vsPath = & $vswherePath -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if (-not $vsPath) { throw 'Visual Studio C++ Build Tools were not found.' }
$cachePath = Join-Path $repoPath 'build/CMakeCache.txt'
if (-not (Test-Path -LiteralPath $cachePath)) { throw 'Configure cmake --preset clang-x64 first.' }
$compilerLine = Get-Content -LiteralPath $cachePath | Where-Object { $_ -match '^CMAKE_CXX_COMPILER:(FILEPATH|STRING)=' } | Select-Object -First 1
if (-not $compilerLine) { throw 'The configured Clang compiler was not found.' }
$compilerPath = ($compilerLine -split '=', 2)[1]
if ([IO.Path]::GetFileName($compilerPath) -ne 'clang-cl.exe') { throw 'The HDR development core requires the Clang preset.' }
$outputPath = Join-Path $repoPath 'build/Debug'
$commandPath = Join-Path $repoPath 'build/thehunter-core-build.cmd'
$vcvarsPath = Join-Path $vsPath 'VC/Auxiliary/Build/vcvars64.bat'
@"
@echo off
call "$vcvarsPath" >nul
if errorlevel 1 exit /b 1
set "PATH=$repoPath\bin;%PATH%"
cd /d "$repoPath"
cmake --build --preset clang-x64-debug --target thehunter-shaders
if errorlevel 1 exit /b 1
"$compilerPath" /nologo /LD /MTd /EHsc /std:c++20 /DNOMINMAX /DWIN32=1 /I"$repoPath\external\reshade" /I"$repoPath\external\gtl\include" /I"$repoPath\build\thehunter.include" "$PSScriptRoot\core.cpp" /Fo"$outputPath\thehunter-core.obj" /Fe"$outputPath\renodx-thehunter-core.dll" /link /IMPLIB:"$outputPath\renodx-thehunter-core.lib"
exit /b %errorlevel%
"@ | Set-Content -LiteralPath $commandPath -Encoding ascii
& $env:ComSpec /d /c $commandPath
if ($LASTEXITCODE -ne 0) { throw "HDR core build failed with exit code $LASTEXITCODE." }
Get-FileHash -LiteralPath (Join-Path $outputPath 'renodx-thehunter-core.dll') -Algorithm SHA256
