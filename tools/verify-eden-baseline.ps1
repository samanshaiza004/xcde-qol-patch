param(
    [string]$LogPath = (Join-Path $env:APPDATA "eden\log\eden_log.txt"),
    [string]$ExpectedBuildId = "92C78BB3DCBBC3F7A3CAF601D7B85F7A36C20907"
)

$ErrorActionPreference = "Stop"

if (-not (Test-Path -LiteralPath $LogPath)) {
    Write-Error "Eden log not found: $LogPath"
    exit 3
}

$log = Get-Content -LiteralPath $LogPath -Raw

$checks = [ordered]@{
    "Update ExeFS applied" = ($log -match "ExeFS: Update .* applied successfully")
    "Expected main build ID" = ($log -match "build_id=$([regex]::Escape($ExpectedBuildId)), name=main")
    "GetMeasuredDelta hook installed" = ($log -match "Installed GetMeasuredDelta hook")
    "SetVSync hook installed" = ($log -match "Installed SetVSync hook")
    "No fatal ARM exception" = ($log -notmatch "Cannot execute instruction at unmapped address")
    "No fail-safe refusal" = ($log -notmatch "Timing hooks not installed")
}

$failed = $false
foreach ($entry in $checks.GetEnumerator()) {
    if ($entry.Value) {
        Write-Host ("PASS  " + $entry.Key)
    } else {
        Write-Host ("FAIL  " + $entry.Key)
        $failed = $true
    }
}

if ($failed) {
    Write-Host ""
    Write-Host "Baseline is not valid. Check that Eden loaded the 1.1.2 Program ExeFS"
    Write-Host "and that title.keys contains the ticket-encrypted title key."
    exit 1
}

Write-Host ""
Write-Host "Baseline checks passed. This only verifies boot/hook prerequisites;"
Write-Host "gameplay, cutscene, audio, save/load and frame-pacing validation is still required."
exit 0
