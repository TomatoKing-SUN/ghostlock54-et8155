# GhostLock54 ET8155 — Scheme C

Exeed ET / SA8155P / Android 11 的 **临时 root** 方案 C：  
通过 adb shell 运行 GhostLock54，提权完成后 **exploit 父进程退出**，由
`ghostlockd` 接管 root 服务，Y 线程不再 busy-spin。

> 仅用于你本人拥有或明确授权的车辆、离线测试环境。  
> 不要在公共道路行驶中使用；root 会降低系统安全性；使用风险自负。

---

## 适用范围

| 项目 | 值 |
|---|---|
| 车型 | Exeed ET / 星纪元 ET |
| SoC | Qualcomm SA8155P |
| Android | 11 |
| 内核 | `5.4.86-qgki-ga13dd3ad5c85-dirty` |

**只支持这个内核**。其他车型/内核不要使用。

---

## 方案 C 做什么

```text
adb shell (uid 2000)
  → ghostlock54-et8155-daemonize --root-check --daemonize
  → first-write: SELinux Enforcing 1 → 0
  → task->cred / real_cred -> init_cred
  → init_cred uid/gid 修复
  → Y 线程 park
  → ghostlockd 启动
  → exploit 父进程退出
  → 只留下 ghostlockd + 守护子进程
```

结果：

- 当前开机获得 **uid=0 临时 root**；
- `ghostlockd` 提供 `--ctl` / `--su`；
- CPU 接近 0，不再 96–107%；
- 不加载内核模块、不刷分区；
- 重启后 root 消失。

---

## 快速开始（Windows）

### 1. 准备 adb

安装 Android Platform Tools，把 `adb` 加入 PATH；  
或者把 `platform-tools\` 放到本目录旁边（脚本会优先使用
`platform-tools\adb.exe`）。

确认：

```powershell
adb devices
adb shell uname -r
# 5.4.86-qgki-ga13dd3ad5c85-dirty
```

### 2. 设备检查

```powershell
.\check-device.bat
```

期望：

```text
[+] device check PASS
```

如果已有 `ghostlock` 进程，先彻底断电，不要 kill。

### 3. 执行方案 C

```powershell
.\run-daemonize.bat
```

或使用菜单：

```powershell
.\start-here.bat
# 选 2
```

### 4. 期望日志

```text
[+] FIRST KERNEL WRITE OK: enforcing 1 -> 0
[+] task->cred -> init_cred
[+] task->real_cred -> init_cred
[+] init_cred uid/gid repaired to 0
[+] ghostlockd started
[+] Y parked; no further respray, CPU released
[+] ROOT CHECK OK: uid=0 gid=0
```

然后：

```sh
/data/local/tmp/ghostlock54-daemonize --su -c id
# uid=0(root)
```

CPU：

```sh
top -b -n 1 | grep -i ghostlock
# 应接近 0
```

---

## 文件

| 文件 | 说明 |
|---|---|
| `ghostlock54-et8155-daemonize` | 方案 C 主二进制，48,240 |
| `ghostlock54-et8155-2d58park` | A 回退（park，不退出），47,688 |
| `ghostlock54-et8155-2D58` | 2D58 回退（真机稳定，CPU 100%），47,384 |
| `run-daemonize.*` | 方案 C 主流程 |
| `run-park2.*` | A 回退 |
| `run-proven.*` | 2D58 回退 |
| `check-device.*` | 只读设备检查 |
| `collect-logs.*` | 日志收集 |
| `install-manager-c.*` | 可选 root 管理 APK |
| `src/` | 方案 C 源码 + 构建说明 |
| `RUNBOOK.md` | 完整复现手册 |
| `C-HANDOFF.md` | 简版交接 |
| `CHANGELOG.md` | 版本记录 |

### SHA256

```text
ghostlock54-et8155-daemonize
  2511DEA2C21E056A876E7C40E59DF76F61C9C6B5611A1E4DF07BB8181BB40EC3

ghostlock54-et8155-2d58park
  B84FFBC1716D889696500E5ECFC58FAB3A20C383D097D8BE884C0A1B90813F8E

ghostlock54-et8155-2D58
  2D581A14F2F4BA8D50A90134560E66F1303B4D77D38AC8B946CD44AA5B90C1B3
```

---

## 回退

```powershell
.\run-park2.bat     # A，不退出，CPU 0
.\run-proven.bat    # 2D58，真机稳定，CPU 100%
```

任何异常先 **彻底断电 >=30 秒**，不要 `adb reboot`，不要 `kill -9`。

---

## 构建

源码在 `src/`，使用 Android NDK r27c：

```bash
aarch64-linux-android30-clang \
  -O2 -Wall -Wextra -std=gnu11 -fPIE -pthread \
  -I. main.c util.c leak.c futex.c globals.c su.c \
  -pie -pthread -o ghostlock54-et8155-daemonize
```

详见 `src/BUILD.md`。

---

## 状态 / 限制

- C 方案已在 ET 真机跑通（2026-12-05），CPU 从 96–107% 降到接近 0；
- first-write 仍是概率性的，失败会 abort，回退 A/2D58；
- root 是内存态，重启后需要重新执行；
- 本仓库**不包含** CVE-2024-31317、KernelSU 或持久化模块；
- 2D58 的源码不可得，仅提供发布二进制；
- 只支持指定内核，其他版本不要尝试。

---

## Success cases

Two third-party packages are archived as release assets:

- **Arrizo 8 2.12.01** — temporary + Magisk-patched boot_b, with original boot
  backup and offsets;
- **Yaoguang Root GUI v2.0.1** — six-step GUI; its own report says it is
  **not real-car tested**, so treat it as dry-run-verified, not confirmed.

See **[SUCCESS-CASES.md](SUCCESS-CASES.md)** and the
[`success-cases-v1.0`](https://github.com/TomatoKing-SUN/ghostlock54-et8155/releases/tag/success-cases-v1.0)
release. These third-party assets are **not** MIT-licensed and are not authored
by this repository.

## Temporary-root offsets

Kernel-build-specific offsets, `gl54` binaries and activation scripts for the
three cases are documented in **[OFFSETS.md](OFFSETS.md)** and published as the
[`offsets-v1.1`](https://github.com/TomatoKing-SUN/ghostlock54-et8155/releases/tag/offsets-v1.1)
release. Boot images, Magisk and MT Manager are not included.

## 安全与法律

- 仅用于自有/授权车辆；
- 不要在行驶中使用；
- 不要用于他人车辆；
- root 会削弱系统安全，可能导致 panic/bootloop；
- 使用即表示你理解风险并自行承担；
- 禁止用于非法用途。

---

## License

MIT，见 [LICENSE](LICENSE)。

## Credits

- GhostLock54 研究/参考实现；
- qunbot/ghostlock54-OPPO-Reno7-5G 的 daemonize/keep-alive 思路；
- 所有在 ET 上参与测试和调试的人。

## English

Temporary root for Exeed ET (SA8155P, Android 11, kernel
`5.4.86-qgki-ga13dd3ad5c85-dirty`). Scheme C runs GhostLock54 from adb shell,
then daemonizes the exploit parent so the Y thread no longer busy-spins.
`ghostlockd` keeps providing `--ctl`/`--su`. No kernel module, no partition
flash. Authorized testing only.


