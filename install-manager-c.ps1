[CmdletBinding()]
param([string]$Serial = "")

$ErrorActionPreference = "Stop"
$here = Split-Path -Parent $MyInvocation.MyCommand.Path
$adb = Join-Path $here "platform-tools\adb.exe"
if (-not (Test-Path $adb)) { $adb = "adb" }
$apk = Join-Path $here "ghostlock-manager-c.apk"
$bin = "/data/local/tmp/ghostlock54-daemonize"
$pkg = "com.ghostlock.manager"

function Invoke-Adb {
    param([Parameter(ValueFromRemainingArguments = $true)][string[]]$AdbArgs)
    if ($Serial) { & $adb -s $Serial @AdbArgs } else { & $adb @AdbArgs }
}
function Fail([string]$msg) {
    Write-Host "`n[-] $msg" -ForegroundColor Red
    exit 1
}

& $adb start-server | Out-Null
if (-not $Serial) {
    $devices = @()
    foreach ($line in (& $adb devices)) {
        if ($line -match '^(\S+)\s+device$') { $devices += $Matches[1] }
    }
    if ($devices.Count -eq 0) { Fail "no adb device" }
    if ($devices.Count -gt 1) { Fail "multiple devices; pass -Serial" }
    $Serial = $devices[0]
}
Write-Host "[*] device=$Serial"
$rel = ((Invoke-Adb shell "uname -r") -join "").Trim()
if ($rel -notmatch '5\.4\.86-qgki-ga13dd3ad5c85') {
    Fail "wrong kernel '$rel'; ET 5.4.86 only"
}

$status = (Invoke-Adb shell "$bin --ctl status") -join "`n"
Write-Host $status
if ($status -notmatch 'running') {
    Fail "ghostlockd not running; run .\run-daemonize.bat first"
}

Write-Host "[*] install manager APK (manager only; it does NOT trigger the exploit)"
Invoke-Adb install -r $apk
if ($LASTEXITCODE -ne 0) { Fail "adb install failed" }

Write-Host "[*] allow manager package in ghostlockd"
Invoke-Adb shell "$bin --ctl allow pkg $pkg"

Write-Host "[*] launch manager"
Invoke-Adb shell "am start -n $pkg/.MainActivity"

Write-Host "`n[+] Manager installed." -ForegroundColor Green
Write-Host "    In the app: Test su / Run as root / status." -ForegroundColor Yellow
Write-Host "    Root is temporary; after reboot run run-daemonize again." -ForegroundColor Yellow
Write-Host "    Do not adb reboot / kill; power-cycle when done." -ForegroundColor Yellow
