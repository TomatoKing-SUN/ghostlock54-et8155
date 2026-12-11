# Tools / packages map

The offset pack is intentionally small. Full third-party packages are in GitHub
release assets; they contain boot images, Magisk/MT and GUI/EXE files and are
**not** MIT-licensed.

| Case | Full package | Status | Temporary-root binary |
|---|---|---|---|
| Arrizo 8 2.12.01 | [Arrizo8-2.12.01-system-root.zip](https://github.com/TomatoKing-SUN/ghostlock54-et8155/releases/download/success-cases-v1.0/Arrizo8-2.12.01-system-root.zip) | claimed temporary + permanent verified | `arrizo8/ghostlock54-g7ph_t18p` |
| Yaoguang v2.0.1 | [Yaoguang-Root-GUI-v2.0.1.zip](https://github.com/TomatoKing-SUN/ghostlock54-et8155/releases/download/success-cases-v1.0/Yaoguang-Root-GUI-v2.0.1.zip) | kit claims permanent; GUI only dry-run | `yaoguang/ghostlock54-daemonize-g7ph_t18p` |
| Ruihu9 PS v1.0 | **not uploaded** (contains boot/Magisk/MT) | 01.07 real-car verified; 06/08 not | `ruihu9/gl54-06z`, `gl54-07z`, `gl54-08` |

## Local tools in this pack

```text
arrizo8/一键root.sh
arrizo8/src/                 # full GhostLock54 source for 20260703 build
yaoguang/gl54-activate.sh
ruihu9/gl54-activate.sh
```

`gl54-activate.sh` does:

```sh
gl54 --leak-only
gl54                 # first write
gl54 --root --no-enforce
```

Arrizo's `一键root.sh` additionally backs up/patch/flash `boot_b` with Magisk.
Yaoguang/Ruihu9 have their own GUI/PS wrappers in the full packages.

## Why the full Ruihu9 package is not uploaded

The Ruihu9 zip contains 64 MiB patched boot images, Magisk, MT Manager, and
other third-party binaries. The device owner asked to publish only the
temporary-root offsets/implementation, so only the small headers, `gl54`
binaries, and activation script are included here.

## Rebuild

Use `arrizo8/src/` as the reference GhostLock54 source. Replace
`kernel_offsets.h` with the target header, then build with NDK r27c:

```bash
aarch64-linux-android30-clang -O2 -Wall -Wextra -std=gnu11 -fPIE -pthread \
  -I. main.c util.c leak.c futex.c globals.c su.c \
  -pie -pthread -o gl54
```

Always verify with `--leak-only` before the first write.
