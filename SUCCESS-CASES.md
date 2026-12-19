# Third-party success cases

This page archives two community root packages for research and device-owner
reproduction. They are **not** authored by this repository's maintainer and are
**not** covered by this repository's MIT license. All rights remain with their
original authors. They are uploaded as-is because the device owner requested
archival; open an issue if you are a rights holder and want an asset removed.

> Permanent root by patching a boot partition is different from Scheme C.
> It can brick the unit, break OTA, or trip verified boot. Read the original
> package's own README first. Use only on a device you own and can recover.

---

## 1. Arrizo 8 (艾瑞泽8) 2.12.01 system root

- Unit: DesaySV `g7ph_t18p` / SA8155P / Android 11
- Kernel: `5.4.86-qgki` (`eng.ici2.20260703.163848`)
- Build: `G7PH_CHERY_CHN_HS_OTA3_03_29575_260709_R`
- Package: `Arrizo8-2.12.01-system-root.zip`

Contents:

- original `boot_b` backup (`boot-orig-g7ph_t18p.img`, 64 MiB);
- adapted GhostLock54 binary `ghostlock54-g7ph_t18p` (48,240 bytes),
  kernel offsets, source;
- Magisk v31.1 patch environment;
- LSPosed module zip.

Method (per its `0-先读我.txt`):

1. adb push GhostLock54, run `--root-check --daemonize` for temporary root;
2. back up `boot_b`;
3. patch `boot_b` with Magisk;
4. `dd` the patched image to `boot_b`, sync, read back and compare SHA256;
5. full power-cycle; Magisk should report installed; `su -c id` → uid 0.

Stated status: temporary root and permanent root verified on that unit;
bootloader unlocked (`flash.locked=0`, `vbstate=orange`), so fastboot recovery
is available. Original boot backup is included.

Hashes from the package:

```text
boot-orig-g7ph_t18p.img
  d93b4ae09a6a1e5605c8235b9ae746da4afffbae19cf1b033f534d67e88b898b
ghostlock54-g7ph_t18p
  044cc41366955055242de22b40eb8e4eeabd834c19e357f6a0a46e80a9dec73c
Magisk-v31.1.apk
  89cefac0a318afa39fb3880c45c87b036c05bc1ebf02a7a715b7f8d7c26ac6e7
LSPosed_7940.zip
  fa7525d7dbecfc7014e52947f994fa692c0776e9c3601e37b0455195c5ab892d
```

Kernel/build must match exactly. If OTA changes the build, offsets and the
binary must be rebuilt and `--leak-only` re-verified before any write.

---

## 2. Yaoguang (瑶光) Root GUI v2.0.1

- Unit family: 星途瑶光 / DesaySV SA8155P / Android 11
- Tool: Windows GUI (`瑶光Root傻瓜模式_v2.0.1.exe`) + Python source
- Package: `Yaoguang-Root-GUI-v2.0.1.zip`

Six-step flow:

1. connect / device check;
2. push files;
3. temporary root via `gl54`;
4. Magisk patch of `boot_b`;
5. write `boot_b`, read back and compare;
6. emergency recovery.

Its own `版本迭代报告` states:

> **未上真车实测**（同 v2.0.0），首次仍建议先开演练模式。

So this is **not a confirmed real-car success case**. Treat v2.0.1 as a
dry-run-verified GUI/tool package, not as proof that the full write step was
executed on a Yaoguang unit. Always run its dry-run mode first and keep the
original boot backup.

The report says v1.1 was an earlier single-file build; v2.x was reconstructed
from it. The EXE bundles adb, fastboot, boot image, gl54, Magisk, and MT
Manager, and is large (~88 MB).

---

## 3. Ruihu9 (瑞虎9) Root PS v1.0

- Unit: 瑞虎9 / DesaySV `g7ph_t18p` / SA8155P / Android 11
- Supported builds: 01.06 / 01.07 / 01.08
- Verified: **01.07 正式版真车完整验证**（`eng.ici2.20250417.180816`）
- 01.06 / 01.08: same mechanism adapted, **not verified on a real car**
- Technical extraction: `offsets-v1.1` (full zip **not** uploaded)

Full package contains:

- `启动车机Root工具.vbs` / `ChejiRoot.ps1` / `engine.ps1` — PowerShell WPF GUI
  and 10-step engine;
- bundled `adb`;
- `boot_patched_06.img` / `boot_patched_07z.img` / `boot_patched_08.img`;
- `gl54-06z` / `gl54-07z` / `gl54-08` + `gl54-activate.sh`;
- `Magisk.apk`, `MTManager.apk`, `magiskpolicy`, `busybox`, `unlock.dex`.

Method:

1. connect and check build/slot;
2. read-only safety check;
3. push `gl54`;
4. `leak-only`;
5. temporary root;
6. verify root;
7. back up current boot;
8. install Magisk + MT Manager (includes a DSV install-restriction bypass);
9. write patched boot to the **active slot only**, read back and compare;
10. emergency restore.

Stated status: 01.07 temporary + permanent root verified on a real car; boot_a
left untouched as A/B fallback.

### Important gaps in this package

- The docs reference `原厂boot备份\boot_orig_07z.img`, but that file is
  **not present in the zip**. Do not flash step ⑨ unless step ⑦ has created a
  verified backup on the device, and copy it to the PC first.
- Only the temporary-root offsets, `gl54` binaries and activation script are
  published in `offsets-v1.1`; the full zip (boot/Magisk/MT) is not uploaded.
- The prebuilt `boot_patched_*.img` images are offline-patched and may lack
  `PREINITDEVICE`; the author's own report says Magisk may report
  `preinit dir not found` and su may not mount. Re-patch with the Magisk App
  (BOOTMODE) or run `boot_patch.sh` on-device.
- 01.06 / 01.08 images are **not real-car verified**.
- The tool can bypass the DesaySV install restriction; that is a security
  weakening and is reset on reboot.
- Keep `boot_a` untouched; know how to restore the original boot before
  starting.

## Common warnings

- These are **device-specific** packages. Do not use on a different model,
  kernel, build, or slot without recomputing offsets and verifying
  `--leak-only`.
- Permanent root requires writing a boot partition. A wrong slot/image can
  brick the unit; keep a verified original boot image and know how to enter
  fastboot/recovery.
- Do not `adb reboot` during/after a kernel or boot write; use a full
  power-cycle as the package instructs.
- Do not run these tools while the vehicle is being driven.
- The repositories' MIT license does **not** apply to these two zips or the
  third-party binaries inside them. They are provided as-is, without warranty,
  for authorized device owners and security research.
- Verify the SHA256 of the downloaded zip before use.

## Assets

| Asset | SHA256 |
|---|---|
| `Arrizo8-2.12.01-system-root.zip` | `3746707295574B8E88ED888B9580DE8381B9C43FD727640B05CA5665875F0947` |
| `Yaoguang-Root-GUI-v2.0.1.zip` | `76AAF60BC8BF7DF3DB7832DA706692B5B2D8C6D4E1BC065DCE46499EC2AA5D69` |

Full packages:

https://github.com/TomatoKing-SUN/ghostlock54-et8155/releases/tag/success-cases-v1.0

Technical offsets/binaries:

https://github.com/TomatoKing-SUN/ghostlock54-et8155/releases/tag/offsets-v1.1



