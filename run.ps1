$root = Split-Path -Path $MyInvocation.MyCommand.Definition -Parent
Set-Location $root
$exe = Join-Path $root "build\bin\HostelEase.exe"
if (-not (Test-Path $exe)) {
    Write-Error "Executable not found. Build the project first with .\build.ps1."
    exit 1
}
& $exe
