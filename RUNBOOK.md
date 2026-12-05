# GhostLock54 ET8155 — 方案 C 完整复现手册

版本：v1.1  
适用：Exeed ET / SA8155P / Android 11  
内核：`5.4.86-qgki-ga13dd3ad5c85-dirty`

---

## 1. 方案 C 是什么

```text
adb shell (uid 2000)
  → ghostlock54-et8155-daemonize --root-check --daemonize
  → first-write: SELinux Enforcing 1 → 0
  → task->cred/real_cred -> init_cred
  → init_cred uid/gid 修复
  → Y 线程 park
  → ghostlockd 启动
  → exploit 父进程退出
  → 只留下 ghostlockd + 守护子进程
```

结果：

- 当前开机获得 **uid=0 临时 root**；
- `ghostlockd` 提供 `--ctl` / `--su`；
- Y 线程不再 busy-spin，CPU 接近 0；
- **不加载模块、不刷分区**；
- 重启后 root 消失，需要重新执行。

---

## 2. 文件清单

| 文件 | 用途 |
|---|---|
| `start-here.bat` | 菜单入口（推荐新手） |
| `check-device.bat` | 只读设备检查 |
| `run-daemonize.bat` | 方案 C 主流程 |
| `run-park2.bat` | A 回退（park，不退出） |
| `run-proven.bat` | 2D58 回退（真机稳定，CPU 100%） |
| `collect-logs.bat` | 收集日志 |
| `install-manager-c.bat` | 可选：安装 root 管理 APK |
| `ghostlock54-et8155-daemonize` | C 主二进制 |
| `ghostlock54-et8155-2d58park` | A 回退二进制 |
| `ghostlock54-et8155-2D58` | 2D58 回退二进制 |
| `platform-tools/adb.exe` | 自带 adb |
| `src-c/` | C 源码 + 构建说明 |

### 关键 SHA256

```text
ghostlock54-et8155-daemonize
  2511DEA2C21E056A876E7C40E59DF76F61C9C6B5611A1E4DF07BB8181BB40EC3

ghostlock54-et8155-2d58park
  B84FFBC1716D889696500E5ECFC58FAB3A20C383D097D8BE884C0A1B90813F8E

ghostlock54-et8155-2D58
  2D581A14F2F4BA8D50A90134560E66F1303B4D77D38AC8B946CD44AA5B90C1B3
```

---

## 3. 前置条件

- Windows PC，USB 线；
- ET 车机已开启 USB 调试；
- `adb devices` 能看到设备；
- 车机内核必须是 `5.4.86-qgki-ga13dd3ad5c85-dirty`；
- 车机没有正在运行的 `ghostlock` 进程；
- 最好刚做过一次**彻底断电重启**。

### 硬性规则

1. 只用 USB adb；
2. **禁止 `adb reboot` / `reboot`**，用彻底断电 >=30 秒；
3. **禁止 `kill -9` / `kill -STOP`**；
4. 不写 boot/system/vendor，不 fastboot；
5. 出现 panic / 自动重启：立即停止，断电 30 秒；
6. 如果已有 ghostlock 进程，先断电，不要 kill。

---

## 4. 快速开始（推荐）

1. 解压整个 zip 到任意目录；
2. 双击 `start-here.bat`；
3. 选 `1` 做设备检查；
4. 选 `2` 执行方案 C；
5. 按屏幕提示验证；
6. 完成后断电。

也可以直接双击：

```text
run-daemonize.bat
```

---

## 5. 手工复现步骤

### 5.1 设备检查

```powershell
.\check-device.bat
```

期望：

```text
[+] device check PASS
```

至少确认：

```text
kernel = 5.4.86-qgki-ga13dd3ad5c85-dirty
ghostlock = none
```

如果内核不对：**停止**。  
如果已有 ghostlock：断电，不要 kill。

### 5.2 执行方案 C

```powershell
.\run-daemonize.bat
```

脚本会：

1. 启动 adb；
2. 检查内核；
3. 检查没有 ghostlock；
4. 校验 C 二进制 hash；
5. push 到 `/data/local/tmp/ghostlock54-daemonize`；
6. 执行：
   ```sh
   nohup /data/local/tmp/ghostlock54-daemonize \
     --root-check --daemonize > /data/local/tmp/daemonize-root.log 2>&1 &
   ```
7. 等待约 24 秒；
8. 打印日志、`getenforce`、`top`、`--ctl status`。

### 5.3 期望日志

```text
[+] FIRST KERNEL WRITE OK: enforcing 1 -> 0
[+] task->cred -> init_cred (attempt 1, uid=...)
[+] task->real_cred -> init_cred
[+] init_cred uid/gid repaired to 0
[+] [PARENT] uid=0 ...
[+] ghostlockd started (pid ...)
[+] Y parked; no further respray, CPU released
[+] ROOT CHECK OK: uid=0 gid=0 (daemon up, no shell)
```

随后：

- 父进程 `_exit(0)`；
- `getenforce` 应为 `Permissive`；
- `top -b -n 1 | grep -i ghostlock` 的 CPU 应接近 0；
- `--ctl status` 应显示 ghostlockd 在运行。

### 5.4 验证 su

```sh
/data/local/tmp/ghostlock54-daemonize --su -c id
```

期望：

```text
uid=0(root) gid=0(root) ...
```

再验证：

```sh
/data/local/tmp/ghostlock54-daemonize --ctl status
/data/local/tmp/ghostlock54-daemonize --ctl list
```

### 5.5 可选：安装管理器 APK

```powershell
.\install-manager-c.bat
```

它会：

- 检查 ghostlockd；
- 安装 `ghostlock-manager-c.apk`；
- `--ctl allow pkg com.ghostlock.manager`；
- 启动管理器。

管理器是 root 后的 UI，不是提权器。

---

## 6. 流程原理

```text
Y 线程：
  perf 泄漏 selinux_state / task_struct / H
  PI deadlock + SIGUSR2 stamp
  sched_setscheduler(Y) 触发 rb_erase 写
  respray 循环

main：
  first write: selinux enforcing 1 -> 0
  cred -> init_cred
  real_cred -> init_cred
  init_cred uid/gid 修复
  Y parked（pause）
  fork ghostlockd
  fork daemon
  parent exit
```

`--daemonize` 的意义：

- exploit 父进程退出，**Y 线程消失**；
- 不再 96–107% CPU；
- ghostlockd 继续提供 root 服务；
- 内核栈不再被 Y 长期占用。

---

## 7. 回退方案

### 7.1 C 失败：first-write 没命中

日志：

```text
first write not observed
[!] first write failed; refusing cred/daemon
```

处理：

1. 断电 30 秒；
2. 重新 `run-daemonize.bat` 一次；
3. 仍失败则：

```powershell
.\run-park2.bat
```

A 方案（park，不退出）。

### 7.2 C 失败：父进程退出后 panic / 重启

说明释放 Y 栈在该设备上不安全。  
改用：

```powershell
.\run-park2.bat
```

或：

```powershell
.\run-proven.bat
```

2D58 是真机稳定版，但 CPU 100%，只适合短时间使用。

### 7.3 C 成功但 ghostlockd 不在

```sh
adb shell cat /data/local/tmp/daemonize-root.log
adb shell ps -A | grep -i ghostlock
```

不要 kill；收集日志后断电。

---

## 8. 日志收集

```powershell
.\collect-logs.bat
```

收集：

```text
daemonize-root.log
park2-root.log
2d58-root.log
stability.log
root-check.log
ghostlock_ps.txt
ghostlock_cmdline.txt
tmp_logs_ls.txt
```

把生成的 `ghostlock-logs-*.zip` 交回。

---

## 9. 清理

- 完成后**彻底断电**，不要 `adb reboot`；
- 不要 kill；
- root 状态只在本次开机，断电清除；
- 不写分区，不加载模块；
- 如果装过管理器，可保留 App；它只在 ghostlockd 运行时有用。

---

## 10. 安全与法律

- 仅用于你自己拥有/授权的车辆；
- 不要用于道路行驶中的车辆；
- root 会降低系统安全性；
- 不要在生产/他人车辆上使用；
- 出现异常立即断电。

---

## 11. 可复现性

- 二进制 hash 见第 2 节；
- 源码：`src-c/`；
- 构建：`src-c/BUILD.md`；
- 版本：`VERSION.json`；
- 所有文件 hash：`SHA256SUMS.txt`。

---

## 12. 常见问题

### Q：必须 adb 吗？

是，方案 C 通过 adb shell 执行 C；重启后 root 消失，需要重新 adb。

### Q：CPU 还会 100% 吗？

C 的 `--daemonize` 会让 Y 线程消失，CPU 接近 0。  
A 是 Y `pause()`，也是 0。  
2D58 是 busy-yield，CPU 100%，只作回退。

### Q：能持久 root 吗？

不能。root 是内存态；重启后需要重新执行。  
持久化需要 KernelSU/刷 boot/zygote 注入等额外方案，不在本包范围。

### Q：会刷分区吗？

不会。只 push 到 `/data/local/tmp`，加载到内存。

### Q：车机管家空白和这个有关吗？

无关；那是车机管家 App 自己的初始化超时。
