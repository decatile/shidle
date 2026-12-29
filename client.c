#include <asm-generic/errno-base.h>
#include <errno.h>
#include <linux/sched.h>
#include <sched.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>

#define HELP                                                                   \
  R"(shidle — Run commands with reduced CPU scheduling priority.

Usage:
shidle [OPTIONS] COMMAND [ARGUMENTS...]

Modes:
(default)       Use SCHED_IDLE scheduling policy.
--sched         Use SCHED_IDLE scheduling policy.
--cgroup        Place the process in a cgroup with cpu.idle=1.
--both          Apply both SCHED_IDLE and cgroup cpu.idle=1.

Options:
-h, --help      Show this help message and exit.
-v, --version   Show version information and exit.

Examples:
# Run with SCHED_IDLE (default)
shidle make -j8

# Run with SCHED_IDLE explicitly
shidle --sched ./heavy-workload

# Run in an idle cgroup
shidle --cgroup python3 script.py

# Apply both scheduling policies
shidle --both ./cpu-intensive-task

Notes:
- SCHED_IDLE is applied to the calling thread before executing the target command.
- Child processes inherit the scheduling policy.
- The scheduling policy persists across execve().
- Cgroup mode places the process in a cgroup configured with cpu.idle=1.
- Cgroup mode requires the shidled helper and appropriate permissions.
- SCHED_IDLE does not impose a CPU usage limit or guarantee a fixed CPU share.

Only one execution mode can be specified.
)"

int ReadResponse(int fd) {
  int ret;
  char resp;
start:
  ret = read(fd, &resp, 1);
  if (ret == -1) {
    if (errno == EINTR) {
      goto start;
    }
    perror("shidle/read");
    fprintf(stderr, "shidle: failed to read from socket\n");
    return 0;
  }
  if (ret == 0) {
    fprintf(stderr, "shidle: failed to read from socket (EOF)\n");
    return 0;
  }
  if (resp != 'Y') {
    fprintf(stderr, "shidle: daemon said no, aborting...\n");
    return 0;
  }
  return 1;
}

void CGroupConfinement() {
  int fd = socket(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0);
  if (fd < 0) {
    perror("shidle/socket");
    exit(1);
  }
  struct sockaddr_un addr = {.sun_family = AF_UNIX,
                             .sun_path = "/run/shidled.sock"};
  if (connect(fd, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
    int acl = errno == EACCES;
    perror("shidle/connect");
    fprintf(stderr, "shidle: failed to connect to shidled socket%s\n",
            acl ? " (socket requires `shidle` group membership)" : "");
    exit(1);
  }
  int ok = ReadResponse(fd);
  close(fd);
  if (!ok) {
    exit(1);
  }
}

void SchedConfinement() {
  struct sched_param param = {0};

  if (sched_setscheduler(0, SCHED_IDLE, &param) == -1) {
    perror("shidle/sched_setscheduler");
    fprintf(
        stderr,
        "shidle: failed to set SCHED_IDLE priority for the current process\n");
    exit(1);
  }
}

int main(int argc, char **argv) {
  if (argc > 1 && !strncmp(argv[1], "--", 2)) {
    argc--;
    argv++;
    if (!strcmp(argv[0], "--help")) {
      fprintf(stderr, HELP);
      return 0;
    } else if (!strcmp(argv[0], "--sched")) {
      SchedConfinement();
    } else if (!strcmp(argv[0], "--cgroup")) {
      CGroupConfinement();
    } else if (!strcmp(argv[0], "--both")) {
      CGroupConfinement();
      SchedConfinement();
    } else {
      fprintf(stderr, "shidle: invalid flag, use --help");
      return 1;
    }
  } else {
    SchedConfinement();
  }
  if (argc > 1) {
    execvp(argv[1], &argv[1]);
    perror("shidle/execvp");
    return 127;
  }
  const char *shell = getenv("SHELL");
  if (!shell || !*shell) {
    shell = "/bin/sh";
  }
  execl(shell, shell, (char *)NULL);
  perror("shidle/execl");
  return 127;
}
