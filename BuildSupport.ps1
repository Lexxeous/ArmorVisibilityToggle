$ErrorActionPreference = 'Stop'

function Assert-SourceCache([string]$ProjectRoot, [string]$BuildDirectory) {
    $cache = Join-Path $BuildDirectory 'CMakeCache.txt'
    if (-not (Test-Path -LiteralPath $cache)) { return }
    $sourceLine = Get-Content -LiteralPath $cache | Where-Object { $_ -match '^CMAKE_HOME_DIRECTORY:INTERNAL=' } | Select-Object -First 1
    if (-not $sourceLine) { throw "Existing cache is missing CMAKE_HOME_DIRECTORY: $cache. Use a new build directory." }
    $cachedRoot = [IO.Path]::GetFullPath(($sourceLine -split '=', 2)[1]).TrimEnd('\', '/')
    $actualRoot = [IO.Path]::GetFullPath($ProjectRoot).TrimEnd('\', '/')
    if (-not [StringComparer]::OrdinalIgnoreCase.Equals($cachedRoot, $actualRoot)) {
        throw "Moved CMake cache: $cache belongs to $cachedRoot, not $actualRoot. Use a new build directory; do not edit dependency cache paths."
    }
}

function Initialize-NativeBuild {
    $vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
    if (-not (Test-Path -LiteralPath $vswhere)) { throw 'Visual Studio Installer/vswhere was not found.' }
    $vsRoot = & $vswhere -latest -version '[17.0,18.0)' -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
    if ($LASTEXITCODE -ne 0 -or -not $vsRoot) { throw 'VS2022 with the x64 C++ toolchain is required.' }
    $bundledCmake = Join-Path $vsRoot 'Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin'
    if (Test-Path -LiteralPath (Join-Path $bundledCmake 'cmake.exe')) {
        $env:PATH = "$bundledCmake;$env:PATH"
    }
    foreach ($command in @('git', 'cmake', 'ctest')) {
        if (-not (Get-Command $command -ErrorAction SilentlyContinue)) { throw "$command was not found. Install VS CMake tools and Git for Windows." }
    }
    # Prefer the installed tool rather than cloning another unpinned vcpkg.
    if (-not $env:VCPKG_ROOT -or -not (Test-Path -LiteralPath (Join-Path $env:VCPKG_ROOT 'scripts\buildsystems\vcpkg.cmake'))) {
        $installedVcpkg = Join-Path $vsRoot 'VC\vcpkg'
        if (Test-Path -LiteralPath (Join-Path $installedVcpkg 'scripts\buildsystems\vcpkg.cmake')) { $env:VCPKG_ROOT = $installedVcpkg }
    }
}

function Assert-ChildPath([string]$Parent, [string]$Child) {
    $prefix = [IO.Path]::GetFullPath($Parent).TrimEnd('\', '/') + [IO.Path]::DirectorySeparatorChar
    $target = [IO.Path]::GetFullPath($Child)
    if (-not $target.StartsWith($prefix, [StringComparison]::OrdinalIgnoreCase)) { throw "Path is outside expected directory: $target" }
}
