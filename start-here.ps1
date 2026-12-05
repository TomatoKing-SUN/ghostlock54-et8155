[CmdletBinding()]
param()

$ErrorActionPreference = "Stop"
$here = Split-Path -Parent $MyInvocation.MyCommand.Path

function Invoke-Step([string]$script) {
    $path = Join-Path $here $script
    if (-not (Test-Path $path)) { Write-Host "[-] missing $script"; return }
    Write-Host ""
    Write-Host "===== $script =====" -ForegroundColor Cyan
    & $path
    Write-Host "===== done: $script =====" -ForegroundColor Cyan
}

while ($true) {
    Clear-Host
    Write-Host "GhostLock54 ET8155 - Scheme C" -ForegroundColor Green
    Write-Host "  1. Device check (no writes)"
    Write-Host "  2. Run Scheme C: root + ghostlockd + daemonize (recommended)"
    Write-Host "  3. Run A: park without parent exit (fallback)"
    Write-Host "  4. Run 2D58: device-proven root, CPU 100% (fallback)"
    Write-Host "  5. Collect logs"
    Write-Host "  Q. Quit"
    Write-Host ""
    $choice = (Read-Host "Select").Trim().ToUpperInvariant()
    switch ($choice) {
        "1" { Invoke-Step "check-device.ps1"; Read-Host "Press Enter" | Out-Null }
        "2" { Invoke-Step "run-daemonize.ps1"; Read-Host "Press Enter" | Out-Null }
        "3" { Invoke-Step "run-park2.ps1"; Read-Host "Press Enter" | Out-Null }
        "4" { Invoke-Step "run-proven.ps1"; Read-Host "Press Enter" | Out-Null }
        "5" { Invoke-Step "collect-logs.ps1"; Read-Host "Press Enter" | Out-Null }
        "Q" { return }
        default { Write-Host "invalid" -ForegroundColor Yellow; Start-Sleep -Milliseconds 500 }
    }
}
