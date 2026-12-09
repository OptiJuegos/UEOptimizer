param(
    [Parameter(Mandatory = $true)][string] $BuildDir,
    [string] $OutputDir = 'dist\OptiUE-portable-x86',
    [string] $MinGWBin = 'C:\msys64\mingw32\bin'
)

$ErrorActionPreference = 'Stop'
Set-StrictMode -Version Latest

$build = [IO.Path]::GetFullPath($BuildDir)
$destination = [IO.Path]::GetFullPath($OutputDir)
$sourceExe = Join-Path $build 'OptiUE.exe'
$outputExe = Join-Path $destination 'OptiUE.exe'
$strip = Join-Path $MinGWBin 'strip.exe'
$objdump = Join-Path $MinGWBin 'objdump.exe'
foreach ($required in @($sourceExe, $strip, $objdump)) {
    if (-not (Test-Path -LiteralPath $required -PathType Leaf)) {
        throw "Required file is missing: $required"
    }
}
if ([string]::Equals($sourceExe, $outputExe,
        [StringComparison]::OrdinalIgnoreCase)) {
    throw 'The portable output cannot overwrite the original build EXE.'
}

# Never overwrite a currently running binary owned by the user.
if (Test-Path -LiteralPath $outputExe -PathType Leaf) {
    $inUse = @(Get-CimInstance Win32_Process -Filter "Name='OptiUE.exe'" |
        Where-Object {
            $_.ExecutablePath -and
            [string]::Equals($_.ExecutablePath, $outputExe,
                [StringComparison]::OrdinalIgnoreCase)
        })
    if ($inUse.Count -ne 0) {
        throw "Portable OptiUE.exe is running (PID $($inUse[0].ProcessId)); refusing to replace it."
    }
}

function Get-PeImports([string] $file) {
    $lines = @(& $objdump -p $file)
    if ($LASTEXITCODE -ne 0) {
        throw "objdump failed for: $file"
    }
    return @($lines | Select-String 'DLL Name:\s*(\S+)' |
        ForEach-Object { $_.Matches[0].Groups[1].Value.ToLowerInvariant() } |
        Sort-Object -Unique)
}

$originalImports = @(Get-PeImports $sourceExe)
$allowedWindowsImports = @(
    'gdiplus.dll', 'msvcrt.dll', 'ole32.dll', 'shell32.dll',
    'advapi32.dll', 'dwmapi.dll', 'gdi32.dll', 'imm32.dll',
    'kernel32.dll', 'netapi32.dll', 'oleaut32.dll', 'user32.dll',
    'userenv.dll', 'uxtheme.dll', 'version.dll', 'winmm.dll',
    'ws2_32.dll', 'wtsapi32.dll'
)
$unexpected = @($originalImports | Where-Object {
    $_ -notin $allowedWindowsImports
})
if ($unexpected.Count -gt 0) {
    throw "Non-Windows DLL imported by OptiUE.exe: $($unexpected -join ', ')"
}

New-Item -ItemType Directory -Path $destination -Force | Out-Null
$temporaryExe = Join-Path $destination 'OptiUE.package.tmp'
if (Test-Path -LiteralPath $temporaryExe) {
    throw "Temporary package file exists; refusing to overwrite: $temporaryExe"
}

try {
    Copy-Item -LiteralPath $sourceExe -Destination $temporaryExe
    & $strip --strip-unneeded $temporaryExe
    if ($LASTEXITCODE -ne 0) {
        throw 'Stripping the portable copy of OptiUE.exe failed.'
    }
    $architecture = & $objdump -f $temporaryExe
    if ($LASTEXITCODE -ne 0 -or ($architecture -join "`n") -notmatch 'pei-i386') {
        throw 'The packaged executable is not PE32 x86.'
    }
    $packagedImports = @(Get-PeImports $temporaryExe)
    if (@(Compare-Object $originalImports $packagedImports).Count -gt 0) {
        throw 'Stripping unexpectedly modified the DLL imports.'
    }
    $resourceHeaders = & $objdump -h $temporaryExe
    if ($LASTEXITCODE -ne 0 -or ($resourceHeaders -join "`n") -notmatch '\.rsrc') {
        throw 'The packaged EXE lost the Windows icon/resource section.'
    }
    Move-Item -LiteralPath $temporaryExe -Destination $outputExe -Force
} finally {
    if (Test-Path -LiteralPath $temporaryExe -PathType Leaf) {
        Remove-Item -LiteralPath $temporaryExe
    }
}

$originalBytes = (Get-Item -LiteralPath $sourceExe).Length
$packagedBytes = (Get-Item -LiteralPath $outputExe).Length
$hash = (Get-FileHash -LiteralPath $outputExe -Algorithm SHA256).Hash
Write-Host "Portable OptiUE ready: $outputExe"
Write-Host "Size: $originalBytes -> $packagedBytes bytes"
Write-Host "Imports: $($packagedImports.Count) Windows DLLs, 0 external DLLs"
Write-Host "SHA256: $hash"
