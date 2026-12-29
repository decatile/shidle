#include <asm-generic/errno-base.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>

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

int main(int argc, char **argv) {
  int fd = socket(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0);
  if (fd < 0) {
    perror("shidle/socket");
    return 1;
  }
  struct sockaddr_un addr = {.sun_family = AF_UNIX,
                             .sun_path = "/run/shidled.sock"};
  if (connect(fd, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
    int acl = errno == EACCES;
    perror("shidle/connect");
    fprintf(stderr, "shidle: failed to connect to shidled socket%s\n",
            acl ? " (socket requires `shidle` group membership)" : "");
    return 1;
  }
  int ok = ReadResponse(fd);
  close(fd);
  if (!ok) {
    return 1;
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
