> 版本：v1.1。完整复现流程、设备检查、回退、源码和 hash 见 RUNBOOK.md；C-HANDOFF.md 为简版交接。

# GhostLock54 ET8155 — 方案 C（daemonize + ghostlockd）交接

## 0. 一句话

在 ET 5.4.86 上跑一次 `--root-check --daemonize`：拿到临时 root 后
**exploit 父进程退出**，由 `ghostlockd` 继续提供 `--su/--ctl`；
原进程里的 Y 线程消失，CPU 不再满载。不加载模块、不刷分区。

## 1. 设备门禁（必须先确认）

只支持：

```text
5.4.86-qgki-ga13dd3ad5c85-dirty
```

当前如果 adb 连的是 `5.15.149-...` 或没有设备，**不要运行**。

```powershell
.\platform-tools\adb.exe shell uname -r
# 必须输出 5.4.86-qgki-ga13dd3ad5c85-dirty
```

`run-daemonize.ps1` 会再次校验，不匹配直接退出。

## 2. 硬性规则

1. USB adb，不要无线 adb；
2. **禁止 `adb reboot` / `reboot`**；用**彻底断电 >=30 秒**；
3. **禁止 `kill -9` / `kill -STOP`**；
4. 不写 boot/system/vendor 分区，不 fastboot；
5. 出现 panic / 自动重启 / bootloop：立即停止，断电 30 秒；仍循环则
   拔 SD 卡/官方恢复；
6. 设备上如果已有 `ghostlock` 进程，先断电，不要 kill。

## 3. 文件与 hash

| 文件 | SHA256 | 说明 |
|---|---|---|
| `ghostlock54-et8155-daemonize` | `2511DEA2C21E056A876E7C40E59DF76F61C9C6B5611A1E4DF07BB8181BB40EC3` | 方案 C 主二进制，48,240 |
| `ghostlock54-et8155-2d58park` | `B84FFBC1716D889696500E5ECFC58FAB3A20C383D097D8BE884C0A1B90813F8E` | 方案 A（park 不退出），47,688 |
| `ghostlock54-et8155-2D58` | `2D581A14F2F4BA8D50A90134560E66F1303B4D77D38AC8B946CD44AA5B90C1B3` | 真机稳定版 2D58，47,384，CPU 100% |
| `ghostlock-manager-c.apk` | `BFBB2E5F3A506D827644883CDD46D97A501803244C088505DB2C7E3C3978D631` | root 后的管理 UI，不是提权器 |

## 4. 执行方案 C

前置：ET 已彻底断电重启、`uname -r` 正确、`ps` 无 ghostlock、adb 稳定。

```powershell
.\run-daemonize.bat
```

脚本执行：

```text
push ghostlock54-et8155-daemonize
--root-check --daemonize
```

期望日志：

```text
[*] pid=... uid=2000 ... (root-check)
...
[+] FIRST KERNEL WRITE OK: enforcing 1 -> 0
[+] task->cred -> init_cred ...
[+] task->real_cred -> init_cred
[+] init_cred uid/gid repaired to 0
[+] [PARENT] uid=0
[+] ghostlockd started (pid ...)
[+] Y parked; no further respray, CPU released
[+] ROOT CHECK OK: uid=0 gid=0 (daemon up, no shell)
```

随后父进程 `_exit(0)`；`run-daemonize` 会等待并打印：

- `getenforce` 应为 `Permissive`；
- `top -b -n 1 | grep -i ghostlock`：CPU 应接近 0（没有 Y 线程）；
- `--ctl status`：`ghostlockd: running`。

手动测一次 su：

```sh
/data/local/tmp/ghostlock54-daemonize --su -c id
```

期望 `Uid: 0 0 0 0`、`CapEff: 0000003fffffffff`、`Seccomp: 0`。

也可以手动测授权：

```sh
/data/local/tmp/ghostlock54-daemonize --ctl list
/data/local/tmp/ghostlock54-daemonize --ctl allow pkg com.example
```

### 4.1 可选：安装管理器 APK

C 成功后再装：

```powershell
.\install-manager-c.bat
```

它会：

1. 检查 ghostlockd running；
2. 安装 `ghostlock-manager-c.apk`
   （SHA256 `BFBB2E5F3A506D827644883CDD46D97A501803244C088505DB2C7E3C3978D631`）；
3. 执行 `--ctl allow pkg com.ghostlock.manager`；
4. 打开管理器。

管理器可以本地执行 `--ctl status/list`、`--su -c`，**不负责 first-write**；
它是已 root 之后的管理 UI，不是“一键提权 APK”。

如果管理器执行失败，先确认：

```sh
/data/local/tmp/ghostlock54-daemonize --ctl status
/data/local/tmp/ghostlock54-daemonize --ctl allow pkg com.ghostlock.manager
```


## 5. 方案 C 失败时

### 5.1 first-write 没命中

日志会出现：

```text
first write not observed
[!] first write failed; refusing cred/daemon
```

停止，断电；不要继续。然后：

```powershell
.\run-proven.bat
```

用 2D58 真机稳定版拿 root（CPU 100%，只短时间用），或：
```powershell
.\run-park2.bat
```
用 A（park，不退出）做对照。

### 5.2 父进程退出后 panic / 自动重启

说明“释放 Y 栈”在 ET 上不安全；C 不可用。停止，断电；改用：

- `run-park2.bat`（A，不退出，Y pause）；或
- `run-proven.bat`（2D58）。

### 5.3 ghostlockd 没起来

看 `--ctl status`、`/data/local/tmp/daemonize-root.log`；
必要时 `collect-logs.bat`。

## 6. 收集日志

```powershell
.\collect-logs.bat
```

新版会收集：

- `daemonize-root.log`
- `park2-root.log`
- `2d58-root.log`
- `stability.log` / `root-check.log`
- `ghostlock_ps.txt` / `ghostlock_cmdline.txt`
- `getenforce`、`uname`、`dmesg tail`

把生成的 `ghostlock-logs-*.zip` 交回。

## 7. 清理

- 完成后由人**彻底断电**，不要 `adb reboot`；
- 不要 kill；所有 root 状态在内存，断电清除；
- 不写分区。

## 8. 这不是什么

- 不是 KernelSU/Magisk，不加载 `kernelsu.ko`；
- 不刷 boot/system/vendor；
- root 只在本次开机有效，重启后失效；
- 只是用 ghostlockd 做临时 root 管理，避免 exploit 线程长期满载；
- 管理器 APK 只是 root 后的 UI，不是一键提权器。

## 9. 需要回传

- `uname -r`、`getenforce`；
- `run-daemonize` 完整输出；
- `top` 的 ghostlock 行、`--ctl status`；
- `--su -c id` 输出；
- `collect-logs` 的 zip；
- 如果 panic/重启：发生时机（first-write 后 / ROOT CHECK 后 / su 后）。



