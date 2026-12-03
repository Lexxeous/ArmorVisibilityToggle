param(
    [switch]$SkipVcpkgBootstrap,
    [switch]$CheckEnvironmentOnly,
    [string]$OutputDirectory = "D:\zips\AVT"
)

$ErrorActionPreference = "Stop"
$ProjectRoot = Split-Path -Parent $MyInvocation.MyCommand.Path
Set-Location $ProjectRoot
. (Join-Path $ProjectRoot 'BuildSupport.ps1')
Initialize-NativeBuild
Assert-SourceCache $ProjectRoot (Join-Path $ProjectRoot 'build')
if ($CheckEnvironmentOnly) {
    Write-Output "Native build preflight passed: $ProjectRoot"
    return
}

Write-Host ""
Write-Host "=== ArmorVisibilityToggle 0.7.0 build ===" -ForegroundColor Cyan
Write-Host "This builds a Windows x64 SKSE/CommonLibSSE-NG DLL."
Write-Host ""

function Require-Command($Name, $Hint) {
    if (-not (Get-Command $Name -ErrorAction SilentlyContinue)) {
        throw "$Name was not found. $Hint"
    }
}

Require-Command "git" "Install Git for Windows first."
Require-Command "cmake" "Install Visual Studio 2022 with Desktop development with C++, including CMake tools."
Require-Command "ctest" "Install the CMake tools component of Visual Studio."

# Use an existing VCPKG_ROOT when available. Otherwise keep a private vcpkg
# checkout inside this project so the setup does not pollute the rest of Windows.
if ($env:VCPKG_ROOT -and (Test-Path "$env:VCPKG_ROOT\scripts\buildsystems\vcpkg.cmake")) {
    $VcpkgRoot = $env:VCPKG_ROOT
} else {
    $VcpkgRoot = Join-Path $ProjectRoot ".deps\vcpkg"

    if (-not (Test-Path $VcpkgRoot)) {
        Write-Host "Cloning vcpkg..." -ForegroundColor Yellow
        New-Item -ItemType Directory -Force -Path (Split-Path $VcpkgRoot) | Out-Null
        git clone https://github.com/microsoft/vcpkg.git $VcpkgRoot
        if ($LASTEXITCODE -ne 0) { throw "vcpkg clone failed." }
    }

    if (-not $SkipVcpkgBootstrap -and -not (Test-Path "$VcpkgRoot\vcpkg.exe")) {
        Write-Host "Bootstrapping vcpkg..." -ForegroundColor Yellow
        & "$VcpkgRoot\bootstrap-vcpkg.bat" -disableMetrics
        if ($LASTEXITCODE -ne 0) { throw "vcpkg bootstrap failed." }
    }
}

$Toolchain = Join-Path $VcpkgRoot "scripts\buildsystems\vcpkg.cmake"
if (-not (Test-Path $Toolchain)) {
    throw "Could not find vcpkg CMake toolchain at: $Toolchain"
}

$BuildDir = Join-Path $ProjectRoot "build"

Write-Host "Configuring CMake..." -ForegroundColor Yellow
cmake `
    -S $ProjectRoot `
    -B $BuildDir `
    -G "Visual Studio 17 2022" `
    -A x64 `
    "-DAVT_BUILD_PLUGIN=ON" `
    "-DAVT_BUILD_TESTS=ON" `
    "-DCMAKE_TOOLCHAIN_FILE=$Toolchain" `
    "-DVCPKG_TARGET_TRIPLET=x64-windows-skse" `
    "-DVCPKG_OVERLAY_TRIPLETS=$ProjectRoot\cmake" `
    "-DVCPKG_OVERLAY_PORTS=$ProjectRoot\ports"

if ($LASTEXITCODE -ne 0) { throw "CMake configure failed." }

Write-Host "Building Release..." -ForegroundColor Yellow
cmake --build $BuildDir --config Release --parallel

if ($LASTEXITCODE -ne 0) { throw "Build failed." }

ctest --test-dir $BuildDir -C Release --output-on-failure
if ($LASTEXITCODE -ne 0) { throw "Visibility/category policy tests failed. No package produced." }

$Dll = Join-Path $BuildDir "mod\SKSE\Plugins\ArmorVisibilityToggle.dll"
if (-not (Test-Path $Dll)) {
    throw "Build completed but expected DLL was not found at $Dll"
}

$DistRoot = Join-Path $ProjectRoot "dist"
$ModRoot = Join-Path $DistRoot "ArmorVisibilityToggle"
$PluginDir = Join-Path $ModRoot "SKSE\Plugins"
New-Item -ItemType Directory -Force -Path $OutputDirectory | Out-Null
$Zip = Join-Path $OutputDirectory "ArmorVisibilityToggle-v0.7.0.zip"

Assert-ChildPath $ProjectRoot $ModRoot
if (Test-Path -LiteralPath $ModRoot) { Remove-Item -LiteralPath $ModRoot -Recurse -Force }
New-Item -ItemType Directory -Force -Path $PluginDir | Out-Null
Copy-Item $Dll (Join-Path $PluginDir "ArmorVisibilityToggle.dll") -Force
Copy-Item (Join-Path $ProjectRoot "config\ArmorVisibilityToggle.ini") $PluginDir -Force
Copy-Item (Join-Path $ProjectRoot "data\*") $ModRoot -Recurse -Force
Copy-Item (Join-Path $ProjectRoot "README.md") (Join-Path $ModRoot "README.md") -Force
Copy-Item (Join-Path $ProjectRoot "CHANGELOG.md") $ModRoot -Force
Copy-Item (Join-Path $ProjectRoot "LICENSE") $ModRoot -Force
Copy-Item (Join-Path $ProjectRoot "docs") $ModRoot -Recurse -Force

if (Test-Path $Zip) { Remove-Item $Zip -Force }
Compress-Archive -Path "$ModRoot\*" -DestinationPath $Zip -Force

Write-Host ""
Write-Host "BUILD COMPLETE" -ForegroundColor Green
Write-Host "DLL: $Dll"
Write-Host "MO2-ready ZIP: $Zip"
Write-Host ""
Write-Host "In MO2: Install a new mod from archive -> choose the ZIP -> enable it -> launch SKSE."
Write-Host "In game: F10 toggles armor rendering for the player and all loaded actors."
Write-Host "Enable ArmorVisibilityToggle.esp in MO2. MCM requires SkyUI and MCM Helper."
Write-Host "Supported runtimes: SE 1.5.97 and Steam AE 1.6.1170."
