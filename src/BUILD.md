# 方案 C 源码构建

源码对应：

```text
ghostlock54-et8155-daemonize
48,240 bytes
SHA256 2511DEA2C21E056A876E7C40E59DF76F61C9C6B5611A1E4DF07BB8181BB40EC3
```

## 工具链

- Android NDK r27c（clang）
- API 30
- Windows/Linux 均可

## 构建

在 `src-c` 目录：

```bash
aarch64-linux-android30-clang \
  -O2 -Wall -Wextra -std=gnu11 -fPIE -pthread \
  -I. \
  main.c util.c leak.c futex.c globals.c su.c \
  -pie -pthread \
  -o ghostlock54-et8155-daemonize
```

Windows 下用 NDK 的 `aarch64-linux-android30-clang.cmd`。

## 说明

- `src-c` 是方案 C 的源码，包含：
  - 2D58-like 单次 first-write + abort；
  - cred/real_cred 重试；
  - Y park（`g_park_y` + `pause()`）；
  - `--daemonize`：fork 后父进程退出，子进程 `setsid` + `pause()`；
  - `ghostlockd` / `--su` / `--ctl`。
- 构建产物 hash 可能因 NDK 小版本/路径略有差异；以 `VERSION.json` 和 `SHA256SUMS.txt` 中的发布二进制为准。
- 不要在 root/ghostlockd 已运行时重复跑 full C。

