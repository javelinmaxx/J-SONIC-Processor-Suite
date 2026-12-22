# Replace a whole VST3 directory so files removed by a rebuild cannot linger.
function Publish-Vst3Bundle {
    param (
        [string]$Source,
        [string]$Directory,
        [switch]$Move
    )
    $name = Split-Path -Path $Source -Leaf
    $target = Join-Path $Directory $name
    $binary = "Contents/x86_64-win/$name"
    $link = [IO.FileAttributes]::ReparsePoint
    if ((Get-Item -LiteralPath $Source -Force).Attributes -band $link) {
        throw "Expected a real bundle at $Source."
    }

    $previous = Get-Item -LiteralPath $target -Force -ErrorAction SilentlyContinue
    if ($previous -and -not ($previous.Attributes -band $link) -and
        -not (Test-Path -LiteralPath (Join-Path $target $binary) -PathType Leaf)) {
        throw "Unexpected item at $target. Move it before rebuilding."
    }

    # A custom build directory may be on another drive. In that case keep
    # the source until the complete bundle has been published successfully.
    $rename = $Move -and ([IO.Path]::GetPathRoot($Source) -eq [IO.Path]::GetPathRoot($target))
    $stage = Join-Path $Directory ([IO.Path]::GetRandomFileName())
    $backup = "$stage.previous"
    try {
        $incoming = $Source
        if (-not $rename) {
            Copy-Item -LiteralPath $Source -Destination $stage -Recurse -Force
            $incoming = $stage
        }
        if ($previous) {
            if ($previous.Attributes -band $link) {
                # Delete just the old junction, never the installation it points to.
                [IO.Directory]::Delete($target)
            } else {
                [IO.Directory]::Move($target, $backup)
            }
        }
        try {
            [IO.Directory]::Move($incoming, $target)
        } catch {
            if ([IO.Directory]::Exists($backup)) {
                [IO.Directory]::Move($backup, $target)
            }
            throw
        }
        if ([IO.Directory]::Exists($backup)) {
            Remove-Item -LiteralPath $backup -Recurse -Force
        }
        if ($Move -and -not $rename) {
            Remove-Item -LiteralPath $Source -Recurse -Force
        }
    } finally {
        if ([IO.Directory]::Exists($stage)) {
            Remove-Item -LiteralPath $stage -Recurse -Force
        }
    }
    return $target
}
