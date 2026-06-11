param(
    [string]$ExlaunchRoot = $env:EXLAUNCH_ROOT,
    [ValidateSet("Fixed60", "Fixed50", "Fixed30", "Fixed120", "Dynamic30_60", "Dynamic30_120")]
    [string]$Mode = "Fixed60",
    [ValidateSet("Interval1", "Interval0", "Interval2", "Disabled")]
    [string]$VSyncPolicy = "Interval1",
    [ValidateSet("Disabled", "Interval0", "Interval1", "Interval2")]
    [string]$NvnPresentPolicy = "Disabled",
    [ValidateSet("Disabled", "AutoReduction")]
    [string]$DrsPolicy = "Disabled"
)

$ErrorActionPreference = "Stop"

if ([string]::IsNullOrWhiteSpace($ExlaunchRoot)) {
    throw "Set EXLAUNCH_ROOT or pass -ExlaunchRoot <path> to an exlaunch checkout."
}

$repoRoot = Split-Path -Parent $PSScriptRoot
$programDir = Join-Path $ExlaunchRoot "source\program"

if (-not (Test-Path -LiteralPath $programDir)) {
    throw "Invalid exlaunch checkout: missing source\program at $ExlaunchRoot"
}

$targetIncludeDir = Join-Path $programDir "xcde_qol"
if (Test-Path -LiteralPath $targetIncludeDir) {
    Remove-Item -LiteralPath $targetIncludeDir -Recurse -Force
}

Copy-Item -LiteralPath (Join-Path $repoRoot "include\xcde_qol") -Destination $targetIncludeDir -Recurse -Force
Copy-Item -LiteralPath (Join-Path $repoRoot "src\runtime.cpp") -Destination (Join-Path $targetIncludeDir "runtime.cpp") -Force
Copy-Item -LiteralPath (Join-Path $repoRoot "src\exlaunch\main.cpp") -Destination (Join-Path $programDir "main.cpp") -Force

$configMk = Join-Path $ExlaunchRoot "config.mk"
if (Test-Path -LiteralPath $configMk) {
    $modeFlag = switch ($Mode) {
        "Fixed30" { "-DXCDE_QOL_MODE_FIXED_30" }
        "Fixed50" { "-DXCDE_QOL_MODE_FIXED_50" }
        "Fixed120" { "-DXCDE_QOL_MODE_FIXED_120" }
        "Dynamic30_60" { "-DXCDE_QOL_MODE_DYNAMIC_30_60" }
        "Dynamic30_120" { "-DXCDE_QOL_MODE_DYNAMIC_30_120" }
        default { "-DXCDE_QOL_MODE_FIXED_60" }
    }

    $vsyncFlag = switch ($VSyncPolicy) {
        "Interval0" { "-DXCDE_QOL_VSYNC_INTERVAL_0" }
        "Interval2" { "-DXCDE_QOL_VSYNC_INTERVAL_2" }
        "Disabled" { "-DXCDE_QOL_DISABLE_VSYNC_POLICY" }
        default { "-DXCDE_QOL_VSYNC_INTERVAL_1" }
    }

    $nvnFlag = switch ($NvnPresentPolicy) {
        "Interval0" { "-DXCDE_QOL_ENABLE_NVN_PRESENT_POLICY -DXCDE_QOL_NVN_PRESENT_INTERVAL_0" }
        "Interval1" { "-DXCDE_QOL_ENABLE_NVN_PRESENT_POLICY -DXCDE_QOL_NVN_PRESENT_INTERVAL_1" }
        "Interval2" { "-DXCDE_QOL_ENABLE_NVN_PRESENT_POLICY -DXCDE_QOL_NVN_PRESENT_INTERVAL_2" }
        default { "" }
    }

    $drsFlag = switch ($DrsPolicy) {
        "AutoReduction" { "-DXCDE_QOL_FORCE_AUTO_REDUCTION" }
        default { "" }
    }

    $content = Get-Content -LiteralPath $configMk -Raw
    $content = $content -replace "(?m)^LOAD_KIND\s*:=.*$", "LOAD_KIND := Module"
    $content = $content -replace "(?m)^PROGRAM_ID\s*:=.*$", "PROGRAM_ID := 0100FF500E34A000"
    $content = $content -replace "(?m)^NPDM_JSON\s*:=.*$", "NPDM_JSON := config.json"
    $content = $content -replace "(?m)^CXX_FLAGS\s*:=.*$", "CXX_FLAGS := -Wno-error=non-c-typedef-for-linkage $modeFlag $vsyncFlag $nvnFlag $drsFlag"
    Set-Content -LiteralPath $configMk -Value $content -NoNewline
}

$configJson = Join-Path $ExlaunchRoot "config.json"
if (Test-Path -LiteralPath $configJson) {
    $content = Get-Content -LiteralPath $configJson -Raw
    $content = $content -replace '"title_id"\s*:\s*"0x[0-9a-fA-F]+"', '"title_id": "0x0100FF500E34A000"'
    Set-Content -LiteralPath $configJson -Value $content -NoNewline
}

"Synced XCDE QoL sources into $programDir with mode $Mode, VSync policy $VSyncPolicy, NVN present policy $NvnPresentPolicy, and DRS policy $DrsPolicy"
