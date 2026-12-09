<#
  Builds the distributable Windows package of Daily Sales Ledger.

  What it does:
    1. configures and builds a Release build      (build\release)
    2. runs every automatic test                   (stops if one fails)
    3. installs the app into a clean folder and runs windeployqt, which copies
       the Qt DLLs and plugins next to the .exe     (dist\DailySalesLedger-<version>-win64)
    4. adds the licence texts and zips the folder   (dist\DailySalesLedger-<version>-win64.zip)

  Usage (PowerShell, from the project folder):
    .\scripts\build-release.ps1
    .\scripts\build-release.ps1 -QtDir C:\Qt\6.11.1\mingw_64
#>
param(
    [string]$QtDir = $env:QT_DIR
)
$ErrorActionPreference = "Stop"

if (-not $QtDir -or -not (Test-Path "$QtDir\bin\windeployqt.exe")) {
    throw "Qt was not found. Set QT_DIR (for example C:\Qt\6.11.1\mingw_64) or pass -QtDir. See docs\WINDOWS_SETUP.md."
}
$env:PATH = "$QtDir\bin;$env:PATH"

$root = Split-Path -Parent $PSScriptRoot
$version = (Select-String -Path "$root\CMakeLists.txt" -Pattern 'VERSION (\d+\.\d+\.\d+)').Matches[0].Groups[1].Value
$build = Join-Path $root "build\release"
$name = "DailySalesLedger-$version-win64"
$dist = Join-Path $root "dist\$name"

function Run([string]$what, [scriptblock]$command) {
    Write-Host "`n==> $what" -ForegroundColor Cyan
    & $command
    if ($LASTEXITCODE -ne 0) { throw "$what failed (exit code $LASTEXITCODE)" }
}

Run "Configure (Release)" { cmake -S $root -B $build -G Ninja -DCMAKE_BUILD_TYPE=Release "-DCMAKE_PREFIX_PATH=$QtDir" -DCMAKE_CXX_COMPILER=g++ }
Run "Build" { cmake --build $build }
Run "Automatic tests" { ctest --test-dir $build --output-on-failure }

if (Test-Path $dist) { Remove-Item -Recurse -Force $dist }
Run "Install + windeployqt" { cmake --install $build --prefix $dist }
Copy-Item -Recurse -Force (Join-Path $root "licenses") (Join-Path $dist "licenses")

$zip = "$dist.zip"
if (Test-Path $zip) { Remove-Item -Force $zip }
Compress-Archive -Path "$dist\*" -DestinationPath $zip
Write-Host "`nDone." -ForegroundColor Green
Write-Host "Folder: $dist"
Write-Host "Zip:    $zip"
Write-Host "Test it on another PC: unzip and double-click DailySalesLedger.exe (no Qt needed)."
