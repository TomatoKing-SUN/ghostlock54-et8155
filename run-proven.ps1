[CmdletBinding()]
param([string]$Serial = "", [int]$Wait = 24, [switch]$TestSu)

$ErrorActionPreference = "Stop"
$here = Split-Path -Parent $MyInvocation.MyCommand.Path
$adb = Join-Path $here "platform-tools\adb.exe"
if (-not (Test-Path $adb)) { $adb = "adb" }
$bin = Join-Path $here "ghostlock54-et8155-2D58"
$remote = "/data/local/tmp/ghostlock54-2d58"
$log = "/data/local/tmp/2d58-root.log"
$expected = "2D581A14F2F4BA8D50A90134560E66F1303B4D77D38AC8B946CD44AA5B90C1B3"

function Invoke-Adb {
    param([Parameter(ValueFromRemainingArguments = $true)][string[]]$AdbArgs)
    if ($Serial) { & $adb -s $Serial @AdbArgs } else { & $adb @AdbArgs }
}

function Fail([string]$msg) {
    Write-Host "`n[-] $msg" -ForegroundColor Red
    Write-Host "[*] STOP. Power-cycle the car fully (>=30 s); do not adb reboot / kill -9."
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
if ($hash -ne $expected) { Fail "2D58 binary hash mismatch: $hash" }

Write-Host "[*] push 2D58 known-good root binary (47,384 / 2D58)"
Invoke-Adb push $bin $remote
if ($LASTEXITCODE -ne 0) { Fail "adb push failed" }
Invoke-Adb shell "chmod 755 $remote"

Write-Host "[*] --root-check (single first write; CPU will spin after success)"
Invoke-Adb shell "nohup $remote --root-check > $log 2>&1 < /dev/null &"
Start-Sleep -Seconds $Wait
$out = (Invoke-Adb shell "cat $log") -join "`n"
Write-Host $out
Write-Host "`n--- getenforce ---"
$enf = (Invoke-Adb shell getenforce) -join ""
Write-Host $enf
Write-Host "`n--- ctl status ---"
Invoke-Adb shell "$remote --ctl status"

if ($out -notmatch 'FIRST KERNEL WRITE OK') { Fail "first write not observed" }
if ($out -notmatch 'ROOT CHECK OK') { Fail "ROOT CHECK OK missing" }
if ($enf -notmatch 'Permissive') { Fail "SELinux is $enf, expected Permissive" }

Write-Host "`n[+] root OK with the device-proven 2D58 binary." -ForegroundColor Green
Write-Host "[!] Y thread spins at ~100% CPU in this version; do not leave it long." -ForegroundColor Yellow
if ($TestSu) {
    Write-Host "--- --su -c id ---"
    Invoke-Adb shell "$remote --su -c id"
} else {
    Write-Host "    Test one su manually:" -ForegroundColor Yellow
    Write-Host "    $remote --su -c id" -ForegroundColor Green
}
Write-Host "[*] When done: full power-cycle; do not adb reboot / kill -9." -ForegroundColor Yellow
