#include "common.h"

uint64_t g_text;
uint64_t g_selinux_state;
uint64_t g_write_value;
uint64_t g_y_task;
uint64_t g_syscall_sp;
uint64_t g_waiter;
uint64_t g_fake_lock;
int g_tid_y;
pid_t g_pid;
int g_armed;
int g_leak_only;

int pi1, pi2, cond;
atomic_int y_ready, y_locked_l2, x_locked_l1, y_parking, x_blocking;
atomic_int y_done, x_done;
atomic_int respray_ready, respray_done;
atomic_uintptr_t respray_parent, respray_value;
atomic_uintptr_t stamp_parent, stamp_value;
atomic_int stamp_done, stamp_status;
atomic_int g_park_y;

