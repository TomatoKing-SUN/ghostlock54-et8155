[CmdletBinding()]
param([string]$Serial = "")

$ErrorActionPreference = "Continue"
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
if ($devices.Count -eq 0) { Write-Host "[-] no adb device" -ForegroundColor Red; exit 1 }
if (-not $Serial) { $Serial = $devices[0] }

$stamp = Get-Date -Format "yyyyMMdd-HHmmss"
$dir = Join-Path $here "logs-$stamp"
New-Item -ItemType Directory -Force -Path $dir | Out-Null

function Save {
    param([string]$Name, [string]$Cmd)
    $out = (Invoke-Adb shell $Cmd) -join "`n"
    $out | Out-File -Encoding utf8 (Join-Path $dir $Name)
    Write-Host "[*] $Name"
}

Save "getenforce.txt" "getenforce"
Save "security_patch.txt" "getprop ro.build.version.security_patch"
Save "build_id.txt" "getprop ro.build.display.id"
Save "uname.txt" "uname -a"
Save "processes.txt" "ps -A | grep -i ghostlock"
Save "ghostlock_ps.txt" "ps -A -o PID,PPID,NAME,ARGS 2>/dev/null | grep -i ghostlock"
Save "ghostlock_cmdline.txt" "cat /proc/`$(pidof ghostlock54-et8155)/cmdline 2>/dev/null | tr '\0' ' '"
Save "first.log" "cat /data/local/tmp/first.log 2>/dev/null"
Save "first-old.log" "cat /data/local/tmp/first-old.log 2>/dev/null"
Save "stability.log" "cat /data/local/tmp/stability.log 2>/dev/null"
Save "daemonize-root.log" "cat /data/local/tmp/daemonize-root.log 2>/dev/null"
Save "park2-root.log" "cat /data/local/tmp/park2-root.log 2>/dev/null"
Save "2d58-root.log" "cat /data/local/tmp/2d58-root.log 2>/dev/null"
Save "root-check.log" "cat /data/local/tmp/root-check.log 2>/dev/null"
Save "root-check-after.log" "cat /data/local/tmp/root-check-after.log 2>/dev/null"
Save "daemon.log" "cat /data/local/tmp/ghostlock/daemon.log 2>/dev/null"
Save "allow.conf" "cat /data/local/tmp/ghostlock/allow.conf 2>/dev/null"
Save "daemon.pid" "cat /data/local/tmp/ghostlock/daemon.pid 2>/dev/null"
Save "dmesg_tail.txt" "dmesg 2>/dev/null | tail -n 200"
Save "getprop_selinux.txt" "getprop | grep -i selinux"
Save "tmp_logs_ls.txt" "ls -l /data/local/tmp/*.log /data/local/tmp/ghostlock 2>/dev/null"

$zip = Join-Path $here "ghostlock-logs-$stamp.zip"
Compress-Archive -Path (Join-Path $dir "*") -DestinationPath $zip -Force
Write-Host "`n[+] logs: $dir" -ForegroundColor Green
Write-Host "[+] zip : $zip" -ForegroundColor Green


