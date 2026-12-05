/* su.c -- minimal managed-root daemon/client for the ET8155 port.
 *
 * The daemon runs as uid 0 (started by --root after the cred swap) and
 * listens on an abstract Unix socket.  A client presents SO_PEERCRED; the
 * daemon allows uid 0 plus any uid/package listed in
 * /data/local/tmp/ghostlock/allow.conf, then forks a root shell.
 */
#include "common.h"
#include <grp.h>
#include <stddef.h>
#include <poll.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/un.h>

#define SU_SOCK_NAME "ghostlock_su"
#define SU_DIR "/data/local/tmp/ghostlock"
#define SU_ALLOW SU_DIR "/allow.conf"
#define SU_LOG SU_DIR "/daemon.log"

struct su_req {
  uint32_t magic;
  uint32_t cmd; /* 1 = shell, 2 = exec */
  uint32_t len;
};

#define SU_MAGIC 0x474c5355u /* GLSU */
#define SU_CMD_SHELL 1
#define SU_CMD_EXEC 2

static int ensure_dir(void) {
  struct stat st;
  if (lstat(SU_DIR, &st) == 0) {
    if (!S_ISDIR(st.st_mode)) {
      if (unlink(SU_DIR) != 0) return -1;
    } else {
      if (st.st_uid != 0) (void)chown(SU_DIR, 0, 0);
      (void)chmod(SU_DIR, 0700);
      return 0;
    }
  }
  return mkdir(SU_DIR, 0700);
}

static void secure_file(const char *path) {
  struct stat st;
  if (lstat(path, &st) == 0 &&
      (!S_ISREG(st.st_mode) || st.st_uid != 0))
    (void)unlink(path);
}

static int pkg_uid(const char *pkg) {
  FILE *f = fopen("/data/system/packages.list", "r");
  char line[512], name[256];
  unsigned uid;
  if (!f) return -1;
  while (fgets(line, sizeof(line), f)) {
    if (sscanf(line, "%255s %u", name, &uid) == 2 && !strcmp(name, pkg)) {
      fclose(f);
      return (int)uid;
    }
  }
  fclose(f);
  return -1;
}

static int uid_allowed(uid_t uid) {
  if (uid == 0) return 1;
  FILE *f = fopen(SU_ALLOW, "r");
  char line[512];
  if (!f) return 0;
  while (fgets(line, sizeof(line), f)) {
    char kind[32], val[256];
    if (sscanf(line, "%31s %255s", kind, val) != 2) continue;
    if (!strcmp(kind, "uid") && (uid_t)atoi(val) == uid) {
      fclose(f);
      return 1;
    }
    if (!strcmp(kind, "pkg") && pkg_uid(val) == (int)uid) {
      fclose(f);
      return 1;
    }
  }
  fclose(f);
  return 0;
}

static int make_abstract(struct sockaddr_un *sa, const char *name) {
  memset(sa, 0, sizeof(*sa));
  sa->sun_family = AF_UNIX;
  sa->sun_path[0] = 0;
  snprintf(sa->sun_path + 1, sizeof(sa->sun_path) - 1, "%s", name);
  return (int)(offsetof(struct sockaddr_un, sun_path) + 1 + strlen(name));
}

static int read_full(int fd, void *buf, size_t n) {
  size_t off = 0;
  while (off < n) {
    ssize_t r = read(fd, (char *)buf + off, n - off);
    if (r <= 0) return -1;
    off += (size_t)r;
  }
  return 0;
}

static void run_root_child(int fd, const struct su_req *r, const char *cmd) {
  dup2(fd, 0);
  dup2(fd, 1);
  dup2(fd, 2);
  if (fd > 2) close(fd);
  chdir("/");
  setenv("PATH", "/sbin:/system/sbin:/system/bin:/system/xbin", 1);
  if (r->cmd == SU_CMD_EXEC)
    execl("/system/bin/sh", "sh", "-c", cmd, (char *)NULL);
  else
    execl("/system/bin/sh", "sh", "-i", (char *)NULL);
  _exit(127);
}

int su_allow_default(void) {
  if (ensure_dir() != 0) return -1;
  secure_file(SU_ALLOW);
  FILE *f = fopen(SU_ALLOW, "a");
  if (!f) return -1;
  fputs("uid 2000\n", f);
  fclose(f);
  return 0;
}

int su_daemon(void) {
  if (ensure_dir() != 0) return 1;
  secure_file(SU_ALLOW);
  secure_file(SU_ALLOW ".tmp");
  secure_file(SU_DIR "/daemon.pid");
  int logfd = open(SU_LOG, O_WRONLY | O_CREAT | O_APPEND, 0600);
  if (logfd >= 0) {
    dup2(logfd, 1);
    dup2(logfd, 2);
    if (logfd > 2) close(logfd);
  }
  signal(SIGCHLD, SIG_IGN);
  signal(SIGPIPE, SIG_IGN);

  int s = socket(AF_UNIX, SOCK_STREAM, 0);
  if (s < 0) return 1;
  struct sockaddr_un sa;
  int len = make_abstract(&sa, SU_SOCK_NAME);
  unlink(SU_SOCK_NAME); /* no-op for abstract, keeps intent */
  if (bind(s, (struct sockaddr *)&sa, len) < 0 || listen(s, 8) < 0)
    return 1;

  {
    char pidbuf[32];
    int n = snprintf(pidbuf, sizeof(pidbuf), "%d\n", (int)getpid());
    int pf = open(SU_DIR "/daemon.pid", O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (pf >= 0) { (void)write(pf, pidbuf, (size_t)n); close(pf); }
  }

  pr_info("[SU] daemon listening on @%s\n", SU_SOCK_NAME);
  for (;;) {
    int c = accept(s, NULL, NULL);
    if (c < 0) continue;
    struct ucred cr;
    socklen_t cl = sizeof(cr);
    if (getsockopt(c, SOL_SOCKET, SO_PEERCRED, &cr, &cl) != 0) {
      close(c);
      continue;
    }
    struct su_req r;
    if (read_full(c, &r, sizeof(r)) != 0 || r.magic != SU_MAGIC ||
        (r.cmd != SU_CMD_SHELL && r.cmd != SU_CMD_EXEC) || r.len > 4096) {
      close(c);
      continue;
    }
    char cmd[4097];
    cmd[0] = 0;
    if (r.len && read_full(c, cmd, r.len) != 0) {
      close(c);
      continue;
    }
    cmd[r.len] = 0;

    if (!uid_allowed(cr.uid)) {
      pr_info("[SU] deny uid=%u pid=%d cmd=%u\n", cr.uid, cr.pid, r.cmd);
      (void)write(c, "denied\n", 7);
      close(c);
      continue;
    }
    pr_info("[SU] allow uid=%u pid=%d cmd=%u\n", cr.uid, cr.pid, r.cmd);
    pid_t p = fork();
    if (p == 0) {
      run_root_child(c, &r, cmd);
      _exit(127);
    }
    close(c);
  }
}

static int connect_su(void) {
  int fd = socket(AF_UNIX, SOCK_STREAM, 0);
  if (fd < 0) return -1;
  struct sockaddr_un sa;
  int len = make_abstract(&sa, SU_SOCK_NAME);
  if (connect(fd, (struct sockaddr *)&sa, len) != 0) {
    close(fd);
    return -1;
  }
  return fd;
}

int su_client(int argc, char **argv) {
  int exec_mode = 0;
  const char *cmd = NULL;
  if (argc >= 2 && (!strcmp(argv[0], "-c") || !strcmp(argv[0], "--command"))) {
    exec_mode = 1;
    cmd = argv[1];
  } else if (argc >= 1 && argv[0][0]) {
    exec_mode = 1;
    cmd = argv[0];
  }

  int fd = connect_su();
  if (fd < 0) {
    pr_error("ghostlockd is not running\n");
    return 1;
  }
  struct su_req r;
  r.magic = SU_MAGIC;
  r.cmd = exec_mode ? SU_CMD_EXEC : SU_CMD_SHELL;
  r.len = cmd ? (uint32_t)strlen(cmd) : 0;
  if (write(fd, &r, sizeof(r)) != (ssize_t)sizeof(r) ||
      (r.len && write(fd, cmd, r.len) != (ssize_t)r.len)) {
    close(fd);
    return 1;
  }
  if (exec_mode) shutdown(fd, SHUT_WR);

  if (exec_mode) {
    char buf[4096];
    ssize_t n;
    while ((n = read(fd, buf, sizeof(buf))) > 0)
      (void)write(1, buf, (size_t)n);
    close(fd);
    return 0;
  }

  struct pollfd pfd[2];
  pfd[0].fd = 0;
  pfd[0].events = POLLIN;
  pfd[1].fd = fd;
  pfd[1].events = POLLIN;
  int stdin_open = 1;
  for (;;) {
    pfd[0].fd = stdin_open ? 0 : -1;
    if (poll(pfd, 2, -1) < 0) break;
    if (pfd[1].revents & (POLLIN | POLLHUP)) {
      char buf[4096];
      ssize_t n = read(fd, buf, sizeof(buf));
      if (n <= 0) break;
      (void)write(1, buf, (size_t)n);
    }
    if (stdin_open && (pfd[0].revents & POLLIN)) {
      char buf[4096];
      ssize_t n = read(0, buf, sizeof(buf));
      if (n <= 0) {
        stdin_open = 0;
        shutdown(fd, SHUT_WR);
      } else {
        (void)write(fd, buf, (size_t)n);
      }
    }
  }
  close(fd);
  return 0;
}

static void allow_add(const char *line) {
  FILE *f = fopen(SU_ALLOW, "a");
  if (!f) {
    pr_error("cannot open %s: %s\n", SU_ALLOW, strerror(errno));
    return;
  }
  fprintf(f, "%s\n", line);
  fclose(f);
  pr_success("added: %s\n", line);
}

static void allow_remove(const char *kind, const char *val) {
  int uid = !strcmp(kind, "uid") ? atoi(val) : -1;
  FILE *f = fopen(SU_ALLOW, "r");
  FILE *o = fopen(SU_ALLOW ".tmp", "w");
  char line[512];
  if (!o) return;
  if (f) {
    while (fgets(line, sizeof(line), f)) {
      char k[32], v[256];
      if (sscanf(line, "%31s %255s", k, v) == 2) {
        if (uid >= 0 && !strcmp(k, "uid") && atoi(v) == uid) continue;
        if (uid >= 0 && !strcmp(k, "pkg") && pkg_uid(v) == uid) continue;
        if (!strcmp(kind, "pkg") && !strcmp(k, "pkg") && !strcmp(v, val)) continue;
      }
      fputs(line, o);
    }
    fclose(f);
  }
  fclose(o);
  rename(SU_ALLOW ".tmp", SU_ALLOW);
  pr_success("removed %s %s\n", kind, val);
}

static void ctl_status(void) {
  int pid = 0;
  FILE *f = fopen(SU_DIR "/daemon.pid", "r");
  if (f) {
    if (fscanf(f, "%d", &pid) != 1) pid = 0;
    fclose(f);
  }
  if (pid > 0 && kill(pid, 0) == 0)
    pr_success("ghostlockd: running (pid %d)\n", pid);
  else
    pr_warning("ghostlockd: not running\n");
  unsigned entries = 0;
  f = fopen(SU_ALLOW, "r");
  if (f) {
    char line[512];
    while (fgets(line, sizeof(line), f))
      if (line[0] && line[0] != '\n' && line[0] != '#') entries++;
    fclose(f);
  }
  pr_info("allowlist: %u entries (%s)\n", entries, SU_ALLOW);
  pr_info("log: %s\n", SU_LOG);
}

int ctl_main(int argc, char **argv) {
  if (getuid() != 0) {
    pr_error("--ctl must run as root (use the root shell)\n");
    return 1;
  }
  if (ensure_dir() != 0) {
    pr_error("cannot secure %s\n", SU_DIR);
    return 1;
  }
  secure_file(SU_ALLOW);
  secure_file(SU_ALLOW ".tmp");
  if (argc < 1) {
    pr_info("usage: --ctl allow <uid|pkg NAME> | deny <uid|pkg NAME> | list | status\n");
    return 1;
  }
  if (!strcmp(argv[0], "status")) { ctl_status(); return 0; }
  if (!strcmp(argv[0], "list")) {
    FILE *f = fopen(SU_ALLOW, "r");
    char line[512];
    if (!f) {
      pr_info("allowlist empty (%s)\n", SU_ALLOW);
      return 0;
    }
    while (fgets(line, sizeof(line), f)) fputs(line, stdout);
    fclose(f);
    return 0;
  }
  if (!strcmp(argv[0], "allow") && argc >= 2) {
    if (!strcmp(argv[1], "pkg") && argc >= 3) {
      int uid = pkg_uid(argv[2]);
      if (uid < 0) {
        pr_error("package not found: %s\n", argv[2]);
        return 1;
      }
      char line[300];
      snprintf(line, sizeof(line), "pkg %s", argv[2]);
      allow_add(line);
      pr_info("package %s -> uid %d\n", argv[2], uid);
      return 0;
    }
    char line[64];
    snprintf(line, sizeof(line), "uid %d", atoi(argv[1]));
    allow_add(line);
    return 0;
  }
  if (!strcmp(argv[0], "deny") && argc >= 2) {
    if (!strcmp(argv[1], "pkg") && argc >= 3)
      allow_remove("pkg", argv[2]);
    else
      allow_remove("uid", argv[1]);
    return 0;
  }
  pr_error("unknown ctl command\n");
  return 1;
}
