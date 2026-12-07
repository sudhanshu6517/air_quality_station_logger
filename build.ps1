#!/usr/bin/env pwsh
# Build script for Air Quality Station Logger on Windows

param(
    [string]$BuildType = "Release",
    [switch]$Clean,
    [switch]$Run,
    [switch]$Export,
    [string]$ExportFile = "air_quality_export.csv"
)

$ProjectRoot = $PSScriptRoot
$BuildDir = Join-Path $ProjectRoot "build"
$ExeName = "air_quality_station.exe"
$ExePath = Join-Path $BuildDir $ExeName

Write-Host "=== Air Quality Station Logger Build ===" -ForegroundColor Cyan
Write-Host "Project: $ProjectRoot" -ForegroundColor Gray
Write-Host "Build Type: $BuildType" -ForegroundColor Gray

if ($Clean) {
    Write-Host "Cleaning build directory..." -ForegroundColor Yellow
    if (Test-Path $BuildDir) {
        Remove-Item -Recurse -Force $BuildDir
    }
}

if (-not (Test-Path $BuildDir)) {
    New-Item -ItemType Directory -Path $BuildDir | Out-Null
}

Set-Location $BuildDir

# Configure
Write-Host "Configuring with CMake..." -ForegroundColor Cyan
cmake .. -DCMAKE_BUILD_TYPE=$BuildType
if ($LASTEXITCODE -ne 0) {
    Write-Error "CMake configuration failed"
    exit $LASTEXITCODE
}

# Build
Write-Host "Building..." -ForegroundColor Cyan
cmake --build . --config $BuildType
if ($LASTEXITCODE -ne 0) {
    Write-Error "Build failed"
    exit $LASTEXITCODE
}

Write-Host "Build successful!" -ForegroundColor Green
Write-Host "Executable: $ExePath" -ForegroundColor Gray

if ($Run) {
    Write-Host "Running..." -ForegroundColor Cyan
    & $ExePath
}

if ($Export) {
    Write-Host "Exporting data to CSV..." -ForegroundColor Cyan
    & $ExePath --export-csv $ExportFile
}