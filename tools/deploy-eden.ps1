param(
    [string]$ExefsSource,
    [string]$EdenLoadRoot = $env:EDEN_LOAD_ROOT,
    [string]$ModName = "XCDE QoL Patch"
)

$ErrorActionPreference = "Stop"

if ([string]::IsNullOrWhiteSpace($EdenLoadRoot)) {
    throw "Set EDEN_LOAD_ROOT or pass -EdenLoadRoot <path> to Eden's user load directory."
}

if ([string]::IsNullOrWhiteSpace($ExefsSource)) {
    $repoRoot = Split-Path -Parent $PSScriptRoot
    $ExefsSource = Join-Path $repoRoot "build\exefs"
}

if (-not (Test-Path -LiteralPath $ExefsSource)) {
    throw "Missing ExeFS source directory: $ExefsSource"
}

$mainNpdm = Join-Path $ExefsSource "main.npdm"
$subsdk9 = Join-Path $ExefsSource "subsdk9"

if (-not (Test-Path -LiteralPath $mainNpdm)) {
    throw "Missing main.npdm in $ExefsSource"
}

if (-not (Test-Path -LiteralPath $subsdk9)) {
    throw "Missing subsdk9 in $ExefsSource"
}

$dest = Join-Path $EdenLoadRoot (Join-Path "0100FF500E34A000" (Join-Path $ModName "exefs"))
New-Item -ItemType Directory -Path $dest -Force | Out-Null

Copy-Item -LiteralPath $mainNpdm -Destination (Join-Path $dest "main.npdm") -Force
Copy-Item -LiteralPath $subsdk9 -Destination (Join-Path $dest "subsdk9") -Force

"Deployed XCDE QoL patch to $dest"
