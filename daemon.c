#define _GNU_SOURCE
#include <asm-generic/socket.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <systemd/sd-daemon.h>
#include <unistd.h>

#define SLICE_PATH "/sys/fs/cgroup/shidle.slice"
#define IDLE_FILE SLICE_PATH "/cpu.idle"
#define PIDS_FILE SLICE_PATH "/cgroup.procs"

void EnsureCallContract() {
  if (geteuid() != 0) {
    fprintf(stderr,
            "shidled requires root privileges to manage its cgroup, but "
            "effective user ID is %d\n",
            geteuid());
    exit(1);
  }

  int n = sd_listen_fds(0);
  if (n < 0) {
    perror("sd_listen_fds");
    exit(1);
  }
  if (n != 1) {
    fprintf(stderr,
            "expected exactly one socket (only systemd socket "
            "activation is supported), %d were passed\n",
            n);
    exit(1);
  }
}

int WriteInt(const char *path, int value) {
  FILE *f = fopen(path, "w");
  if (!f) {
    perror("fopen");
    fprintf(stderr, "failed to open %s to write\n", path);
    return 0;
  }
  int ok = fprintf(f, "%d", value) >= 0;
  if (!ok) {
    perror("fprintf");
    fprintf(stderr, "failed to write to %s\n", path);
  }
  if (fclose(f) < 0) {
    perror("fclose");
    fprintf(stderr, "failed to close %s\n", path);
    return 0;
  }
  return ok;
}

void EnsureSliceIsReady() {
  if (mkdir(SLICE_PATH, 0555) < 0 && errno != EEXIST) {
    perror("mkdir");
    fprintf(stderr, "failed to create directory at %s\n", SLICE_PATH);
    exit(1);
  }
  if (!WriteInt(IDLE_FILE, 1)) {
    fprintf(stderr, "failed to set cpu.idle=1\n");
    exit(1);
  }
}

int ExtractPID(int fd) {
  struct ucred cred;
  socklen_t len = sizeof(cred);
  if (getsockopt(fd, SOL_SOCKET, SO_PEERCRED, &cred, &len) < 0) {
    fprintf(stderr, "failed to get socket credentials\n");
    return -1;
  }
  return cred.pid;
}

int HandleClientInner(int fd) {
  int pid = ExtractPID(fd);
  if (pid < 0) {
    return 0;
  }
  if (!WriteInt(PIDS_FILE, pid)) {
    return 0;
  }
  return 1;
}

void HandleClient(int fd) {
  const char *buf = HandleClientInner(fd) ? "Y" : "N";
  if (send(fd, buf, 1, MSG_NOSIGNAL) < 0) {
    perror("write");
    fprintf(stderr, "failed to respond to the client\n");
  }
}

int main() {
  EnsureCallContract();
  EnsureSliceIsReady();
  int listen_fd = SD_LISTEN_FDS_START;
  for (;;) {
    int client_fd = accept4(listen_fd, NULL, NULL, SOCK_CLOEXEC);
    if (client_fd < 0) {
      if (errno == EINTR) {
        continue;
      }
      perror("accept4");
      exit(1);
    }
    HandleClient(client_fd);
    close(client_fd);
  }
}
