<#
.SYNOPSIS
Build and install the J-Sonic Windows x64 VST3 suite.
.EXAMPLE
.\build-windows-all.ps1
.EXAMPLE
.\build-windows-all.ps1 -NoInstall -Parallel 8 -Zip
#>
[CmdletBinding()]
param (
    [ValidateRange(1, 1024)]
    [int]$Parallel = [Environment]::ProcessorCount,
    [string]$BuildDirectory = 'build/windows-all',
    [ValidateSet('Auto', 'Ninja', 'VisualStudio')]
    [string]$Generator = 'Auto',
    [switch]$Zip,
    [switch]$NoInstall
)

$ErrorActionPreference = 'Stop'
if ($env:OS -ne 'Windows_NT') {
    throw 'Run this script on Windows with Visual Studio 2022 and CMake 3.22 or newer.'
}
Get-Command cmake -ErrorAction Stop | Out-Null

# Ninja uses the developer shell's compiler and SDK environment. Use the
# Visual Studio generator in a regular PowerShell session.
$ninjaReady = (Get-Command ninja -ErrorAction SilentlyContinue) -and
    (Get-Command cl.exe -ErrorAction SilentlyContinue) -and
    ($env:VSCMD_ARG_TGT_ARCH -eq 'x64')
if ($Generator -eq 'Auto') {
    $Generator = if ($ninjaReady) { 'Ninja' } else { 'VisualStudio' }
}
if ($Generator -eq 'Ninja' -and -not $ninjaReady) {
    throw 'For Ninja, start an x64 Visual Studio Developer PowerShell with Ninja on PATH.'
}

if (-not [IO.Path]::IsPathRooted($BuildDirectory)) {
    $BuildDirectory = Join-Path $PSScriptRoot $BuildDirectory
}
$build = Join-Path $BuildDirectory ($Generator.ToLowerInvariant())
$arguments = @()
if ($Generator -eq 'Ninja') {
    $arguments += @('-G', 'Ninja', '-DCMAKE_BUILD_TYPE=Release')
    $cache = Get-Command sccache -CommandType Application -ErrorAction SilentlyContinue
    $launcher = if ($cache) { $cache.Source } else { '' }
    $arguments += @("-DCMAKE_C_COMPILER_LAUNCHER=$launcher", "-DCMAKE_CXX_COMPILER_LAUNCHER=$launcher")
} else {
    $arguments += @('-G', 'Visual Studio 17 2022', '-A', 'x64')
}

Write-Host "Building the Windows x64 suite with $Generator and $Parallel jobs."
& cmake -S (Join-Path $PSScriptRoot 'projects') -B $build @arguments `
    '-DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreaded$<$<CONFIG:Debug>:Debug>'
if ($LASTEXITCODE -ne 0) { throw "CMake configuration failed (exit $LASTEXITCODE)." }

$version = @(Select-String -LiteralPath (Join-Path $build 'CMakeCache.txt') `
    -Pattern '^CMAKE_PROJECT_VERSION:STATIC=([0-9]+\.[0-9]+\.[0-9]+)$')
if ($version.Count -ne 1) { throw 'CMake did not configure a single suite version.' }
$version = $version[0].Matches[0].Groups[1].Value

& cmake --build $build --config Release --target JSonicPlugins --parallel $Parallel
if ($LASTEXITCODE -ne 0) { throw "Windows suite build failed (exit $LASTEXITCODE)." }

$bundles = @(Get-Content -LiteralPath (Join-Path $build 'bundles-Release.txt') |
    Where-Object { $_ -ne '' })
if ($bundles.Count -eq 0) { throw 'CMake did not list any VST3 bundles.' }
foreach ($bundle in $bundles) {
    $name = Split-Path -Path $bundle -Leaf
    $binary = Join-Path $bundle "Contents/x86_64-win/$name"
    if ($name -notlike '*.vst3' -or -not (Test-Path -LiteralPath $binary -PathType Leaf)) {
        throw "Windows VST3 binary missing: $binary"
    }
}

$dist = Join-Path $PSScriptRoot "dist/windows/$version/VST3"
New-Item -ItemType Directory -Force -Path $dist | Out-Null
if (-not $NoInstall) {
    $installed = Join-Path $env:LOCALAPPDATA 'Programs/Common/VST3'
    New-Item -ItemType Directory -Force -Path $installed | Out-Null
}
foreach ($bundle in $bundles) {
    $name = Split-Path -Path $bundle -Leaf
    $product = Join-Path $dist $name
    if (-not $NoInstall) {
        $target = Join-Path $installed $name
        Copy-Item -LiteralPath $bundle -Destination $installed -Recurse -Force
        Write-Host "Installed: $target"
    }

    # Delete a junction itself without traversing its installed target.
    $previous = Get-Item -LiteralPath $product -Force -ErrorAction SilentlyContinue
    if ($previous -and ($previous.Attributes -band [IO.FileAttributes]::ReparsePoint)) {
        [IO.Directory]::Delete($product)
    } elseif ($previous -and -not $NoInstall) {
        if (-not (Test-Path -LiteralPath (Join-Path $product "Contents/x86_64-win/$name") -PathType Leaf)) {
            throw "Unexpected item at $product. Move it before rebuilding."
        }
        Remove-Item -LiteralPath $product -Force -Recurse
    }
    if ($NoInstall) {
        Copy-Item -LiteralPath $bundle -Destination $dist -Recurse -Force
    } else {
        New-Item -ItemType Junction -Path $product -Target $target | Out-Null
    }
    Write-Host "Product: $product"
}

$note = Join-Path $PSScriptRoot "dist/windows/$version/VERSION.md"
& cmake "-DRELEASE_VERSION=$version" "-DNOTE_PATH=$note" `
    -P (Join-Path $PSScriptRoot 'scripts/export-version-note.cmake')
if ($LASTEXITCODE -ne 0) { throw "Version note export failed (exit $LASTEXITCODE)." }

if ($Zip) {
    $archive = Join-Path $PSScriptRoot "dist/windows/$version/J-Sonic-Suite-$version-Windows-x64-VST3.zip"
    Compress-Archive -LiteralPath ($bundles + @($note)) -DestinationPath $archive -Force
    Write-Host "Release ZIP: $archive"
}
