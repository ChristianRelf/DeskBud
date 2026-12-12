# Configures, builds, tests or runs DeskBud from any PowerShell prompt on Windows.
#   tools\dev.ps1 build|test|run [-Config release|debug]
param(
    [ValidateSet('build', 'test', 'run')] [string]$Task = 'build',
    [ValidateSet('release', 'debug')] [string]$Config = 'release'
)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot

if (-not $env:QT_ROOT) {
    $kit = Get-ChildItem "$HOME\deskbud-tools\Qt\*\msvc2022_64", 'C:\Qt\*\msvc2022_64' -ErrorAction SilentlyContinue |
        Sort-Object { [version]$_.Parent.Name } | Select-Object -Last 1
    if (-not $kit) { throw 'Qt 6 for MSVC 2022 was not found. Set QT_ROOT to its msvc2022_64 folder.' }
    $env:QT_ROOT = $kit.FullName -replace '\\', '/'
}
if (-not (Get-Command cl -ErrorAction SilentlyContinue)) {
    $vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
    $vs = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
    if (-not $vs) { throw 'Visual Studio C++ build tools were not found.' }
    cmd /c "`"$vs\VC\Auxiliary\Build\vcvars64.bat`" >nul && set" | ForEach-Object {
        if ($_ -match '^([^=]+)=(.*)$') { Set-Item "env:$($Matches[1])" $Matches[2] }
    }
}
$env:PATH = "$env:QT_ROOT/bin;$env:PATH"

Push-Location $root
try {
    if (-not (Test-Path "build\$Config\CMakeCache.txt")) { cmake --preset $Config; if ($LASTEXITCODE) { exit $LASTEXITCODE } }
    cmake --build --preset $Config; if ($LASTEXITCODE) { exit $LASTEXITCODE }
    if ($Task -eq 'test') { ctest --preset $Config; exit $LASTEXITCODE }
    if ($Task -eq 'run') { & "build\$Config\bin\DeskBud.exe" }
} finally { Pop-Location }
