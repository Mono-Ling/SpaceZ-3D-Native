<#
.SYNOPSIS
    Builds the Unity native plugin SpaceZ_3D_Native.dll via the CMake project.

.DESCRIPTION
    Thin wrapper around CMake.  Every compile/link setting (flags, defines,
    SIMD baseline, CRT, LTO, output layout, source collection) lives in
    CMakeLists.txt / cmake\SpaceZSimd.cmake -- this script only drives CMake:

        configure : cmake -S <root> -B UnityPlugin\build\temp [-A x64 first time]
        build     : cmake --build UnityPlugin\build\temp --config Debug|Release
                            --target SpaceZ_3D_Native

    Layout (all under UnityPlugin\build):
        debug\SpaceZ_3D_Native.dll (+ SpaceZ_3D_Native.pdb)   Debug output
        release\SpaceZ_3D_Native.dll                          Release output
        temp\                                                 CMake build tree:
            CMakeCache.txt, CMakeFiles\, *.obj, compiler pdbs, import lib

.PARAMETER Config
    debug (default) or release.

.PARAMETER Clean
    Delete UnityPlugin\build\temp first: fresh configure and full rebuild.
    Output DLLs in UnityPlugin\build\<config> are overwritten by the new build.

.EXAMPLE
    powershell -ExecutionPolicy Bypass -File .tools\build-unity.ps1 -Config release
#>
[CmdletBinding()]
param(
    [ValidateSet('debug', 'release')]
    [string]$Config = 'debug',

    [switch]$Clean
)

Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'

$Root = Split-Path -Parent $PSScriptRoot
$Temp = Join-Path $Root 'UnityPlugin\build\temp'
$Name = if ($Config -eq 'debug') { 'Debug' } else { 'Release' }

$cmake = Get-Command cmake.exe -ErrorAction SilentlyContinue
if (-not $cmake) { throw 'cmake.exe not found on PATH' }

# Last exit code of Invoke-Cmake.  The helper cannot return it directly:
# cmake's stdout flows through the output stream (to the console, unmodified
# bytes), so the exit code is stashed here instead.
$script:LastCode = 0

function Invoke-Cmake([string[]]$Arguments) {
    # Run cmake un-piped so the console receives raw bytes: MSBuild switches
    # to UTF-8 when stdout is redirected, and PS 5.1 would decode that with
    # the OEM code page (mojibake).  ErrorActionPreference is relaxed locally
    # because PS 5.1 turns native stderr into error records when a caller
    # redirects the script output; the exit code is the only source of truth.
    $saved = $ErrorActionPreference
    $ErrorActionPreference = 'Continue'
    try {
        & $cmake.Source @Arguments
        $script:LastCode = $LASTEXITCODE
    }
    finally {
        $ErrorActionPreference = $saved
    }
}

try {
    if ($Clean -and (Test-Path -LiteralPath $Temp)) {
        Remove-Item -LiteralPath $Temp -Recurse -Force
    }

    # -A x64 only on the first configure: a cached tree pins its generator
    # and platform, passing it again makes CMake abort.
    $cfgArgs = @('-S', $Root, '-B', $Temp)
    if (-not (Test-Path -LiteralPath (Join-Path $Temp 'CMakeCache.txt'))) {
        $cfgArgs += @('-A', 'x64')
    }

    Write-Host "[BUILD] configure  $Temp" -ForegroundColor Cyan
    Invoke-Cmake $cfgArgs
    if ($script:LastCode -ne 0) { throw "cmake configure failed (exit code $script:LastCode)" }

    Write-Host "[BUILD] build      SpaceZ_3D_Native ($Name)" -ForegroundColor Cyan
    Invoke-Cmake @('--build', $Temp, '--config', $Name, '--target', 'SpaceZ_3D_Native', '--parallel')
    if ($script:LastCode -ne 0) { throw "cmake build failed (exit code $script:LastCode)" }

    $dll = Join-Path $Root "UnityPlugin\build\$Config\SpaceZ_3D_Native.dll"
    if (-not (Test-Path -LiteralPath $dll)) { throw "build finished but $dll does not exist" }
    $file = Get-Item -LiteralPath $dll
    Write-Host ("[OK]    {0}  ({1:n0} bytes)" -f $dll, $file.Length) -ForegroundColor Green
    exit 0
}
catch {
    Write-Host "[ERROR] $($_.Exception.Message)" -ForegroundColor Red
    exit 1
}
