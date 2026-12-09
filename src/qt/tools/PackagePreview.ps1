param(
    [Parameter(Mandatory=$true)][string]$BuildDir,
    [Parameter(Mandatory=$true)][string]$QtBin,
    [Parameter(Mandatory=$true)][string]$QtPlugins
)

$ErrorActionPreference = 'Stop'
$build = (Resolve-Path -LiteralPath $BuildDir).Path
$bin = (Resolve-Path -LiteralPath $QtBin).Path
$plugins = (Resolve-Path -LiteralPath $QtPlugins).Path
$executable = Join-Path $build 'OptiUE.exe'
$platform = Join-Path $plugins 'platforms\qwindows.dll'
$objdump = Join-Path $bin 'objdump.exe'
foreach ($required in @($executable, $platform, $objdump)) {
    if (-not (Test-Path -LiteralPath $required -PathType Leaf)) {
        throw "Required Qt runtime file not found: $required"
    }
}

$platform_dir = Join-Path $build 'platforms'
New-Item -ItemType Directory -Path $platform_dir -Force | Out-Null
$platform_copy = Join-Path $platform_dir 'qwindows.dll'
Copy-Item -LiteralPath $platform -Destination $platform_copy -Force

$pending = New-Object 'System.Collections.Generic.Queue[string]'
$visited = New-Object 'System.Collections.Generic.HashSet[string]' ([StringComparer]::OrdinalIgnoreCase)
$pending.Enqueue($executable)
$pending.Enqueue($platform_copy)
$copied = 0
while ($pending.Count -gt 0) {
    $file = $pending.Dequeue()
    if (-not $visited.Add($file)) { continue }
    $imports = & $objdump -p $file
    if ($LASTEXITCODE -ne 0) { throw "Could not inspect PE imports: $file" }
    foreach ($line in $imports) {
        if ($line -notmatch 'DLL Name:\s*(\S+)') { continue }
        $library = $Matches[1]
        $available = Join-Path $bin $library
        if (-not (Test-Path -LiteralPath $available -PathType Leaf)) { continue }
        $destination = Join-Path $build $library
        if (-not (Test-Path -LiteralPath $destination -PathType Leaf)) {
            Copy-Item -LiteralPath $available -Destination $destination
            $copied++
        }
        $pending.Enqueue($destination)
    }
}

[System.IO.File]::WriteAllText(
    (Join-Path $build 'qt.conf'),
    "[Paths]`r`nPlugins=.`r`n",
    [System.Text.Encoding]::ASCII)
## Legacy builds used to copy these into the output directory. They now live
## in OptiUE.exe's Qt resource collection; remove stale copies only
## from this build directory, not from source or from user game folders.
foreach ($asset in @(
    'background.png', 'opti-logo.png', 'optiue.png',
    'Inter-Regular.ttf', 'Inter-Bold.ttf', 'INTER-LICENSE.txt',
    'qt-theme.qss', 'engine-detection.json', 'strings\es.json'
)) {
    $loose = Join-Path $build $asset
    if (Test-Path -LiteralPath $loose -PathType Leaf) {
        Remove-Item -LiteralPath $loose -Force
    }
}
$stringsDirectory = Join-Path $build 'strings'
if ((Test-Path -LiteralPath $stringsDirectory -PathType Container) -and
    -not (Get-ChildItem -LiteralPath $stringsDirectory -Force)) {
    Remove-Item -LiteralPath $stringsDirectory
}
Write-Output "Qt preview runtime ready: $copied DLLs copied, platform plugin installed."
