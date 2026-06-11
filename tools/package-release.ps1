param(
    [string]$ExefsSource,
    [string]$OutputDir,
    [string]$ModName = "XCDE QoL Patch",
    [string]$Version = "v0.1.0"
)

$ErrorActionPreference = "Stop"

$repoRoot = Split-Path -Parent $PSScriptRoot

if ([string]::IsNullOrWhiteSpace($OutputDir)) {
    $OutputDir = Join-Path $repoRoot "release"
}

if ([string]::IsNullOrWhiteSpace($ExefsSource)) {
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

New-Item -ItemType Directory -Path $OutputDir -Force | Out-Null

$safeVersion = $Version -replace '[^A-Za-z0-9._-]', '-'
$packageName = "XCDE-QoL-Patch-$safeVersion-Eden"
$stageRoot = Join-Path $OutputDir $packageName
$zipPath = Join-Path $OutputDir "$packageName.zip"

if (Test-Path -LiteralPath $stageRoot) {
    Remove-Item -LiteralPath $stageRoot -Recurse -Force
}

if (Test-Path -LiteralPath $zipPath) {
    Remove-Item -LiteralPath $zipPath -Force
}

$modRoot = Join-Path $stageRoot $ModName
$modExefs = Join-Path $modRoot "exefs"
New-Item -ItemType Directory -Path $modExefs -Force | Out-Null

Copy-Item -LiteralPath $mainNpdm -Destination (Join-Path $modExefs "main.npdm") -Force
Copy-Item -LiteralPath $subsdk9 -Destination (Join-Path $modExefs "subsdk9") -Force
Copy-Item -LiteralPath (Join-Path $repoRoot "README.md") -Destination (Join-Path $modRoot "README.md") -Force
Copy-Item -LiteralPath (Join-Path $repoRoot "LICENSE.md") -Destination (Join-Path $modRoot "LICENSE.md") -Force
Copy-Item -LiteralPath (Join-Path $repoRoot "NOTICE.md") -Destination (Join-Path $modRoot "NOTICE.md") -Force

Compress-Archive -LiteralPath (Join-Path $stageRoot $ModName) -DestinationPath $zipPath -Force

"Created release package: $zipPath"
