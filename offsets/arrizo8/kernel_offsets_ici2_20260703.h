/* kernel_offsets.h -- DesaySV g7ph_t18p / SA8155P / 5.4.86-qgki
 *                     build eng.ici2.20260703.163848
 *                     ici2@94c10890eb67, SMP PREEMPT Fri Jul 3 15:47:08 CST 2026
 *
 * 由 boot_b.img -> kernel Image -> vmlinux-to-elf 恢复符号后计算：
 *   所有符号偏移 = 符号地址 - _text(0xffffffc010080000)
 * 栈几何/结构体字段经 llvm-objdump(capstone) 反汇编逐条核对，
 * 与参考 build (ET/瑶光) 完全一致，沿用原常量。
 */
#ifndef GHOSTLOCK54_KERNEL_OFFSETS_H
#define GHOSTLOCK54_KERNEL_OFFSETS_H

#include <stdint.h>

#define LINK_TEXT UINT64_C(0xffffffc010080000)

/* ---- 符号偏移（本 build 实测，vmlinux.elf 读出）----------------------- */
#define OFF_INIT_TASK             UINT64_C(0x02241540) /* init_task            */
#define OFF_INIT_CRED             UINT64_C(0x0224CC00) /* init_cred            */
#define OFF_SELINUX_STATE         UINT64_C(0x0240A118) /* selinux_state        */
#define OFF_LOG_BUF               UINT64_C(0x023B09AC) /* __log_buf            */
#define OFF_TASK_STATE            UINT64_C(0x004CAA00) /* task_state()         */
#define OFF_FUTEX_WAIT_REQUEUE_PI UINT64_C(0x002BFF3C) /* futex_wait_requeue_pi*/
#define OFF_KALLSYMS_LOOKUP_NAME  UINT64_C(0x002CF114) /* kallsyms_lookup_name */
#define OFF_SEL_READ_ENFORCE      UINT64_C(0x00690728) /* sel_read_enforce()   */

/* enforcing 位于 selinux_state+1：sel_read_enforce 的 ldrb w3,[x8,#1] 与
 * avc_denied 的 ldrb w12,[x0,#1] 均已反汇编确认。 */
#define SELINUX_ENFORCING_OFF     UINT64_C(0x1)

/* ---- task_struct 字段（沿用，栈几何已验证一致）----------------------- */
#define TASK_PI_LOCK              UINT64_C(0x80C)
#define TASK_PI_WAITERS           UINT64_C(0x818)
#define TASK_PI_WAITERS_LEFTMOST  UINT64_C(0x820)
#define TASK_PI_BLOCKED_ON        UINT64_C(0x830)
#define TASK_CRED                 UINT64_C(0x740)
#define TASK_REAL_CRED            UINT64_C(0x738)
#define TASK_SECCOMP              UINT64_C(0x7E8)

/* ---- rt_mutex_waiter 布局（5.4） ------------------------------------- */
#define WAITER_TREE_ENTRY         UINT64_C(0x00)
#define WAITER_PI_TREE_ENTRY      UINT64_C(0x18)
#define WAITER_TASK               UINT64_C(0x30)
#define WAITER_LOCK               UINT64_C(0x38)
#define WAITER_PRIO               UINT64_C(0x40)
#define WAITER_DEADLINE           UINT64_C(0x48)
#define WAITER_SIZE               UINT64_C(0x50)

/* ---- 栈几何（反汇编核对，与参考 build 完全一致）---------------------
 * el0_svc_common stp sp,#-0x40 / futex sub sp,#0x70 / do_futex #0x20 /
 * futex_wait_requeue_pi #0x1a0, waiter @ sp+0x98 /
 * rt_sigreturn #0x30 / restore_sigframe #0x60 /
 * restore_fpsimd #0x30 + #0x220  —— 均一致。 */
#define STACK_H_LOW14             UINT64_C(0x3E70)
#define WAITER_FROM_H             UINT64_C(0x198)
#define FPSIMD_BASE_FROM_H        UINT64_C(0x2E0)
#define STAMP_VREGS_OFF           UINT64_C(0x148)
#define FAKE_LOCK_FROM_H          UINT64_C(0x2D8)
#define FAKE_LOCK_VREGS_OFF       UINT64_C(0x08)
#define FAKE_LOCK_SPAN            UINT64_C(0x58)

/* KASLR: _text = image_base + 0x80000, 低21位 0x80000 */
#define TEXT_LOW21                UINT64_C(0x80000)
#define SELINUX_STATE_LOW21       UINT64_C(0x40A118)
#define SEL_READ_ENFORCE_SAMPLE_LOW21 UINT64_C(0x690728)

#define LOG_BUF_SIZE              UINT64_C(0x40000)

#endif /* GHOSTLOCK54_KERNEL_OFFSETS_H */
