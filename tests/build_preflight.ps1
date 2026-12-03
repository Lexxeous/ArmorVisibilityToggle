$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot '..\BuildSupport.ps1')
$tempRoot = Join-Path ([IO.Path]::GetTempPath()) ('AVT OOO build checks ' + [guid]::NewGuid().ToString('N'))
$checks = 0
function Check([bool]$ok, [string]$message) {
    if (-not $ok) { throw $message }
    $script:checks++
}
function MustReject([scriptblock]$action, [string]$message) {
    $rejected = $false
    try { & $action } catch { $rejected = $true }
    Check $rejected $message
}
try {
    $source = Join-Path $tempRoot 'source with spaces'
    $build = Join-Path $source 'build'
    New-Item -ItemType Directory -Path $build -Force | Out-Null
    Assert-SourceCache $source $build
    Check $true 'A fresh source must be accepted.'
    Set-Content -LiteralPath (Join-Path $build 'CMakeCache.txt') -Value ('CMAKE_HOME_DIRECTORY:INTERNAL=' + $source.Replace('\', '/'))
    Assert-SourceCache $source $build
    Check $true 'Matching paths with spaces must be accepted.'
    Assert-SourceCache $source.ToUpperInvariant() $build
    Check $true 'Windows source paths are case insensitive.'
    MustReject { Assert-SourceCache (Join-Path $tempRoot 'moved source') $build } 'A moved cache must be refused.'
    Check ((Get-Content -LiteralPath (Join-Path $build 'CMakeCache.txt')) -match 'source with spaces') 'Cache must remain unmodified.'
    Set-Content -LiteralPath (Join-Path $build 'CMakeCache.txt') -Value '# truncated cache'
    MustReject { Assert-SourceCache $source $build } 'An incomplete cache must be refused.'
    Assert-ChildPath $tempRoot $build
    Check $true 'Nested staging path should be valid.'
    MustReject { Assert-ChildPath $tempRoot $tempRoot } 'Never delete the staging parent itself.'
    MustReject { Assert-ChildPath $tempRoot ($tempRoot + '-other\stage') } 'Prefix-sibling paths are not descendants.'
    MustReject { Assert-ChildPath $tempRoot (Join-Path $tempRoot '..\escape') } 'Reject a normalized escape.'
    $oldPath = $env:PATH
    try {
        # Reproduce a regular shell with Git but without VS/CMake on PATH.
        $env:PATH = ((Split-Path (Get-Command git).Source) + ';' + $env:SystemRoot + '\System32')
        Initialize-NativeBuild
        Check ([bool](Get-Command cmake -ErrorAction SilentlyContinue)) 'Bundled CMake recovery failed.'
        Check ([bool](Get-Command ctest -ErrorAction SilentlyContinue)) 'Bundled CTest recovery failed.'
        Check (Test-Path -LiteralPath (Join-Path $env:VCPKG_ROOT 'scripts\buildsystems\vcpkg.cmake')) 'Installed vcpkg recovery failed.'
    } finally { $env:PATH = $oldPath }
    Write-Output "$checks Windows build preflight checks passed"
} finally {
    Assert-ChildPath ([IO.Path]::GetTempPath()) $tempRoot
    if (Test-Path -LiteralPath $tempRoot) { Remove-Item -LiteralPath $tempRoot -Recurse -Force }
}
