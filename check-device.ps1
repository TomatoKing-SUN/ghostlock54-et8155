[CmdletBinding()]
param([string]$Serial = "")

$ErrorActionPreference = "Stop"
$here = Split-Path -Parent $MyInvocation.MyCommand.Path
$adb = Join-Path $here "platform-tools\adb.exe"
if (-not (Test-Path $adb)) { $adb = "adb" }

function Invoke-Adb {
    param([Parameter(ValueFromRemainingArguments = $true)][string[]]$AdbArgs)
    if ($Serial) { & $adb -s $Serial @AdbArgs } else { & $adb @AdbArgs }
}

& $adb start-server | Out-Null
$devices = @()
foreach ($line in (& $adb devices)) {
    if ($line -match '^(\S+)\s+device$') { $devices += $Matches[1] }
}
if ($devices.Count -eq 0) {
    Write-Host "[-] no adb device. Connect ET by USB and enable USB debugging." -ForegroundColor Red
    exit 1
}
if (-not $Serial) {
    if ($devices.Count -gt 1) {
        Write-Host "[-] multiple devices; pass -Serial <serial>" -ForegroundColor Red
        exit 1
    }
    $Serial = $devices[0]
}

$rel = ((Invoke-Adb shell "uname -r") -join "").Trim()
$patch = ((Invoke-Adb shell "getprop ro.build.version.security_patch") -join "").Trim()
$enf = ((Invoke-Adb shell "getenforce") -join "").Trim()
$bootSel = ((Invoke-Adb shell "getprop ro.boot.selinux") -join "").Trim()
$ps = (Invoke-Adb shell "ps -A | grep -i ghostlock") -join "`n"

Write-Host "[*] serial       : $Serial"
Write-Host "[*] kernel       : $rel"
Write-Host "[*] security     : $patch"
Write-Host "[*] getenforce   : $enf"
Write-Host "[*] boot selinux : $bootSel"
Write-Host "[*] ghostlock    :"
if ($ps.Trim()) { Write-Host $ps } else { Write-Host "    (none)" }

$ok = $true
if ($rel -notmatch '5\.4\.86-qgki-ga13dd3ad5c85') {
    Write-Host "[-] wrong kernel; this package is ET 5.4.86 only" -ForegroundColor Red
    $ok = $false
}
if ($ps.Trim()) {
    Write-Host "[-] ghostlock already running; full power-cycle first" -ForegroundColor Red
    $ok = $false
}
if ($enf -notmatch 'Permissive') {
    Write-Host "[!] SELinux is $enf; C can set Permissive but first-write must succeed" -ForegroundColor Yellow
}

if ($ok) {
    Write-Host "`n[+] device check PASS" -ForegroundColor Green
    exit 0
} else {
    Write-Host "`n[-] device check FAIL" -ForegroundColor Red
    exit 1
}
