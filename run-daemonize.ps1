[CmdletBinding()]
param([string]$Serial = "", [int]$Wait = 24, [switch]$TestSu)

$ErrorActionPreference = "Stop"
$here = Split-Path -Parent $MyInvocation.MyCommand.Path
$adb = Join-Path $here "platform-tools\adb.exe"
if (-not (Test-Path $adb)) { $adb = "adb" }
$bin = Join-Path $here "ghostlock54-et8155-daemonize"
$remote = "/data/local/tmp/ghostlock54-daemonize"
$log = "/data/local/tmp/daemonize-root.log"
$expected = "2511DEA2C21E056A876E7C40E59DF76F61C9C6B5611A1E4DF07BB8181BB40EC3"

function Invoke-Adb {
    param([Parameter(ValueFromRemainingArguments = $true)][string[]]$AdbArgs)
    if ($Serial) { & $adb -s $Serial @AdbArgs } else { & $adb @AdbArgs }
}
function Fail([string]$msg) {
    Write-Host "`n[-] $msg" -ForegroundColor Red
    Write-Host "[*] STOP. Full power-cycle (>=30 s); do not adb reboot / kill -9." -ForegroundColor Yellow
    exit 1
}

& $adb start-server | Out-Null
$devices = @()
foreach ($line in (& $adb devices)) {
    if ($line -match '^(\S+)\s+device$') { $devices += $Matches[1] }
}
if ($devices.Count -eq 0) { Fail "no adb device" }
if (-not $Serial) {
    if ($devices.Count -gt 1) { Fail "multiple devices; pass -Serial" }
    $Serial = $devices[0]
}
$rel = ((Invoke-Adb shell "uname -r") -join "").Trim()
Write-Host "[*] device=$Serial kernel=$rel"
if ($rel -notmatch '5\.4\.86-qgki-ga13dd3ad5c85') {
    Fail "wrong kernel '$rel'; this binary is ET 5.4.86 only"
}
$ps = (Invoke-Adb shell "ps -A | grep -i ghostlock") -join "`n"
if ($ps.Trim()) { Write-Host $ps; Fail "ghostlock already running; power-cycle first" }

$hash = (Get-FileHash $bin -Algorithm SHA256).Hash
if ($hash -ne $expected) { Fail "daemonize binary hash mismatch: $hash" }

Write-Host "[*] push daemonize binary (48,240 / 2511)"
Invoke-Adb push $bin $remote
if ($LASTEXITCODE -ne 0) { Fail "adb push failed" }
Invoke-Adb shell "chmod 755 $remote"

Write-Host "[*] --root-check --daemonize (parent exits; ghostlockd persists)"
Invoke-Adb shell "nohup $remote --root-check --daemonize > $log 2>&1 < /dev/null &"
Start-Sleep -Seconds $Wait
$out = (Invoke-Adb shell "cat $log") -join "`n"
Write-Host $out
Write-Host "`n--- getenforce ---"
$enf = (Invoke-Adb shell getenforce) -join ""
Write-Host $enf
Write-Host "`n--- top (expect ~0 CPU after 'Y parked') ---"
Invoke-Adb shell "top -b -n 1 | grep -i ghostlock"
Write-Host "`n--- ctl status ---"
Invoke-Adb shell "$remote --ctl status"

if ($out -notmatch 'FIRST KERNEL WRITE OK') { Fail "first write not observed" }
if ($out -notmatch 'ROOT CHECK OK') { Fail "ROOT CHECK OK missing" }
if ($enf -notmatch 'Permissive') { Fail "SELinux is $enf, expected Permissive" }
if ($out -notmatch 'Y parked') { Fail "park marker missing" }

Write-Host "`n[+] root OK and Y parked." -ForegroundColor Green
if ($TestSu) {
    Write-Host "--- --su -c id ---"
    Invoke-Adb shell "$remote --su -c id"
} else {
    Write-Host "    Test one su manually:" -ForegroundColor Yellow
    Write-Host "    $remote --su -c id" -ForegroundColor Green
}
Write-Host "[*] Full power-cycle when done; do not adb reboot / kill -9." -ForegroundColor Yellow




