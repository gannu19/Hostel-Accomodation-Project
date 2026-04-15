param(
    [string]$BuildDir = "build",
    [string]$Configuration = "Release"
)

$root = Split-Path -Path $MyInvocation.MyCommand.Definition -Parent
Set-Location $root

if (-not (Get-Command cmake -ErrorAction SilentlyContinue)) {
    Write-Error "CMake is required. Install CMake and rerun this script."
    exit 1
}

cmake -S . -B $BuildDir
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
cmake --build $BuildDir --config $Configuration
