# Exercise the suite script with a simulated CMake build and isolated install.
$ErrorActionPreference = 'Stop'
$root = Join-Path ([IO.Path]::GetTempPath()) ([IO.Path]::GetRandomFileName())
$repo = Split-Path -Parent $PSScriptRoot
$oldLocal = $env:LOCALAPPDATA
$oldOS = $env:OS
try {
    $env:LOCALAPPDATA = Join-Path $root 'User Profile'
    $env:OS = 'Windows_NT'
    $dist = Join-Path $root 'dist/windows/0.8.5/VST3'
    $installed = Join-Path $env:LOCALAPPDATA 'Programs/Common/VST3'
    $buildRoot = Join-Path $root 'build/windows-all/visualstudio'
    $builder = Join-Path $root 'build-windows-all.ps1'
    $name = 'Test Plugin.vst3'
    $product = Join-Path $dist $name
    $target = Join-Path $installed $name
    $artifact = Join-Path $buildRoot $name
    $binary = "Contents/x86_64-win/$name"
    foreach ($path in @($dist, $installed, $buildRoot, "$root/scripts")) {
        New-Item -ItemType Directory -Force -Path $path | Out-Null
    }
    Copy-Item "$repo/build-windows-all.ps1" $builder
    Copy-Item "$PSScriptRoot/collect-windows-bundle.ps1" "$root/scripts/"
    function cmake {
        if ($args[0] -eq '-S') {
            Set-Content "$buildRoot/CMakeCache.txt" 'CMAKE_PROJECT_VERSION:STATIC=0.8.5'
            Set-Content "$buildRoot/bundles-Release.txt" $artifact
        } elseif ($args[0] -eq '--build') {
            New-Item -ItemType Directory -Force -Path "$artifact/Contents/x86_64-win" | Out-Null
            Set-Content "$artifact/$binary" $revision
        } else {
            Set-Content "$root/dist/windows/0.8.5/VERSION.md" 'Test build'
        }
    }
    $LASTEXITCODE = 0
    New-Item -ItemType Directory -Force -Path "$target/Contents/x86_64-win" | Out-Null
    Set-Content "$target/$binary" 'original'
    $kind = if ($oldOS -eq 'Windows_NT') { 'Junction' } else { 'SymbolicLink' }
    New-Item -ItemType $kind -Path $product -Target $target | Out-Null

    $revision = 'first'
    & $builder -Generator VisualStudio -NoInstall
    if ((Test-Path $artifact) -or (Get-Item $product).LinkType -or
        (Get-Content "$product/$binary") -ne 'first' -or
        (Get-Content "$target/$binary") -ne 'original') {
        throw 'Export-only build did not safely replace the old link.'
    }

    Set-Content "$product/stale" 'old'
    Set-Content "$target/stale" 'old'
    $revision = 'second'
    & $builder -Generator VisualStudio -Zip
    if ((Test-Path $artifact) -or (Get-Item $product).LinkType -or
        (Test-Path "$target/stale") -or (Test-Path "$product/stale") -or
        (Get-Content "$target/$binary") -ne 'second') {
        throw 'Install failed to replace complete bundles.'
    }
    Set-Content "$target/$binary" 'edited'
    if ((Get-Content "$product/$binary") -ne 'second') { throw 'Export is not independent.' }
    Expand-Archive -Path "$root/dist/windows/0.8.5/*.zip" -DestinationPath "$root/unpacked"
    if ((Get-Content "$root/unpacked/$name/$binary") -ne 'second' -or
        -not (Test-Path "$root/unpacked/VERSION.md")) { throw 'ZIP contents incomplete.' }
    Write-Host 'Windows bundle export checks passed.'
} finally {
    $env:LOCALAPPDATA = $oldLocal
    $env:OS = $oldOS
    if (Test-Path $root) { Remove-Item -LiteralPath $root -Recurse -Force }
}
