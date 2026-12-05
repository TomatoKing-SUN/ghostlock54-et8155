#include "common.h"

static struct timespec t_start;

void timer_reset(void) { clock_gettime(CLOCK_MONOTONIC, &t_start); }

double timer_ms(void) {
  struct timespec n;
  clock_gettime(CLOCK_MONOTONIC, &n);
  return (n.tv_sec - t_start.tv_sec) * 1000.0 +
         (n.tv_nsec - t_start.tv_nsec) / 1000000.0;
}

int wait_atomic_ms(atomic_int *v, long ms) {
  struct timespec s, n;
  clock_gettime(CLOCK_MONOTONIC, &s);
  for (;;) {
    if (atomic_load_explicit(v, memory_order_acquire)) return 1;
    clock_gettime(CLOCK_MONOTONIC, &n);
    long el = (n.tv_sec - s.tv_sec) * 1000L +
              (n.tv_nsec - s.tv_nsec) / 1000000L;
    if (el > ms) return 0;
    sched_yield();
  }
}

int read_enforce(void) {
  int fd = open("/sys/fs/selinux/enforce", O_RDONLY | O_CLOEXEC);
  if (fd < 0) return -1;
  char c = 0;
  ssize_t n = read(fd, &c, 1);
  close(fd);
  if (n != 1) return -1;
  if (c == '0') return 0;
  if (c == '1') return 1;
  return -1;
}

void log_context(const char *tag) {
  char buf[256] = {0};
  int fd = open("/proc/self/attr/current", O_RDONLY | O_CLOEXEC);
  if (fd >= 0) {
    ssize_t n = read(fd, buf, sizeof(buf) - 1);
    close(fd);
    if (n > 0) {
      char *nl = strchr(buf, '\n');
      if (nl) *nl = 0;
    }
  }
  pr_info("%s: context=%s\n", tag, buf[0] ? buf : "?");
}

void log_self_status(void) {
  FILE *f = fopen("/proc/self/status", "r");
  char line[256];
  if (!f) return;
  while (fgets(line, sizeof(line), f)) {
    if (!strncmp(line, "Seccomp:", 8) ||
        !strncmp(line, "CapEff:", 7) ||
        !strncmp(line, "NoNewPrivs:", 11)) {
      char *nl = strchr(line, '\n');
      if (nl) *nl = 0;
      pr_info("self: %s\n", line);
    }
  }
  fclose(f);
}
