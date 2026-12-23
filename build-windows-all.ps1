<#
.SYNOPSIS
Build and install the J-Sonic Windows x64 VST3 suite.
.EXAMPLE
.\build-windows-all.ps1
.EXAMPLE
.\build-windows-all.ps1 -NoInstall -Parallel 8 -Zip
.EXAMPLE
.\build-windows-all.ps1 -Plugin Tan,ANG -Publish
#>
[CmdletBinding()]
param (
    [ValidateRange(1, 1024)]
    [int]$Parallel = [Environment]::ProcessorCount,
    [string]$BuildDirectory = 'build/windows-all',
    [ValidateSet('Auto', 'Ninja', 'VisualStudio')]
    [string]$Generator = 'Auto',
    [Alias('Plugins')]
    [string[]]$Plugin,
    [switch]$List,
    [switch]$NoSync,
    [switch]$Publish,
    [switch]$Draft,
    [switch]$Zip,
    [switch]$NoInstall
)

$ErrorActionPreference = 'Stop'
$inventory = @(Select-String -LiteralPath (Join-Path $PSScriptRoot 'projects/PluginVersion.cmake') `
    -Pattern '^set\(J_SONIC_VERSION_([A-Za-z0-9_]+) ' | ForEach-Object { $_.Matches[0].Groups[1].Value })
if (!$inventory.Count) { throw 'Empty plugin inventory.' }
if ($List) { $inventory; return }
if ($Draft -and !$Publish) { throw '-Draft requires -Publish.' }
$selected = $inventory
if ($PSBoundParameters.ContainsKey('Plugin')) {
    $selected = @($Plugin -split ',' | ForEach-Object {
        $key = $_.Trim()
        if ($inventory -cnotcontains $key) { throw "Unknown plugin '$key'. Use -List for project names." }
        $key
    } | Select-Object -Unique)
    if (!$selected.Count) { throw 'Empty plugin selection.' }
}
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

if (!$NoSync -and (Test-Path -LiteralPath (Join-Path $PSScriptRoot '.git'))) {
    $paths = @($selected | ForEach-Object { "projects/$_" })
    & git -C $PSScriptRoot submodule sync --recursive -- @paths
    if ($LASTEXITCODE) { throw 'Submodule sync failed.' }
    & git -C $PSScriptRoot submodule update --init --recursive --checkout --jobs 4 --depth 1 -- @paths
    if ($LASTEXITCODE) { throw 'Could not check out pinned plugins. Use -NoSync for local development.' }
}

if (-not [IO.Path]::IsPathRooted($BuildDirectory)) {
    $BuildDirectory = Join-Path $PSScriptRoot $BuildDirectory
}
if ($Publish) {
    $publisher = Join-Path $PSScriptRoot 'scripts/publish-plugins.py'
    $staging = Join-Path ([IO.Path]::GetTempPath()) ([IO.Path]::GetRandomFileName())
    New-Item -ItemType Directory -Path $staging | Out-Null
    try {
        & python $publisher prepare-windows $staging "$Draft" @selected
        if ($LASTEXITCODE) { throw 'Windows publication preflight failed.' }
        $pending = Get-Content -Raw -LiteralPath (Join-Path $staging 'pending')
        if (!$pending) { return }
        $options = @{ Plugin = ($pending -split ';'); Generator = $Generator; Parallel = $Parallel
                      BuildDirectory = $BuildDirectory; NoSync = $true; NoInstall = $NoInstall; Zip = $Zip }
        & $PSCommandPath @options
        $tree = Join-Path $BuildDirectory ($Generator.ToLowerInvariant())
        $package = (Select-String -LiteralPath "$tree/CMakeCache.txt" -Pattern '^CMAKE_PROJECT_VERSION:STATIC=(.+)$').Matches[0].Groups[1].Value
        & python $publisher upload $staging $package "$tree/bundles-Release.txt"
        if ($LASTEXITCODE) { throw 'Windows publication failed.' }
    } finally {
        Remove-Item -LiteralPath $staging -Recurse -Force
    }
    return
}

$build = Join-Path $BuildDirectory ($Generator.ToLowerInvariant())
$selection = if ($selected.Count -eq $inventory.Count) { '' } else { $selected -join ';' }
$arguments = @("-DJ_SONIC_PLUGINS:STRING=$selection")
if ($Generator -eq 'Ninja') {
    $arguments += @('-G', 'Ninja', '-DCMAKE_BUILD_TYPE=Release')
    $cache = Get-Command sccache -CommandType Application -ErrorAction SilentlyContinue
    $launcher = if ($cache) { $cache.Source } else { '' }
    $arguments += @("-DCMAKE_C_COMPILER_LAUNCHER=$launcher", "-DCMAKE_CXX_COMPILER_LAUNCHER=$launcher")
} else {
    $arguments += @('-G', 'Visual Studio 17 2022', '-A', 'x64')
}

Write-Host "Building $($selected -join ', ') for Windows x64 with $Generator and $Parallel jobs."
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
if ($bundles.Count -ne $selected.Count) { throw 'Unexpected VST3 bundle count.' }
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
. (Join-Path $PSScriptRoot 'scripts/collect-windows-bundle.ps1')
$products = @(foreach ($bundle in $bundles) {
    Publish-Vst3Bundle -Source $bundle -Directory $dist -Move
})
foreach ($product in $products) {
    Write-Host "Product: $product"
    if (-not $NoInstall) {
        $target = Publish-Vst3Bundle -Source $product -Directory $installed
        Write-Host "Installed: $target"
    }
}

$label = if ($selection) { "J-Sonic-$($selected -join '-')" } else { 'J-Sonic-Suite' }
$noteName = if ($selection) { "$label-VERSION.md" } else { 'VERSION.md' }
$note = Join-Path $PSScriptRoot "dist/windows/$version/$noteName"
& cmake "-DPLUGIN_SELECTION=$selection" "-DRELEASE_VERSION=$version" "-DNOTE_PATH=$note" `
    -P (Join-Path $PSScriptRoot 'scripts/export-version-note.cmake')
if ($LASTEXITCODE -ne 0) { throw "Version note export failed (exit $LASTEXITCODE)." }

if ($Zip) {
    $archive = Join-Path $PSScriptRoot "dist/windows/$version/$label-$version-Windows-x64-VST3.zip"
    Compress-Archive -LiteralPath ($products + @($note)) -DestinationPath $archive -Force
    Write-Host "Release ZIP: $archive"
}
