# shidle

A small utility for running a process tree inside a dedicated cgroup (`/sys/fs/cgroup/shidle.slice`) with `cpu.idle=1`.

Useful for long-running builds and other workloads that should have minimal impact on the rest of the system.

```sh
# Launch the default shell inside the cgroup
shidle
```

```sh
# Execute a command inside the cgroup
shidle command [args...]
```

The latter simply calls `execvp()` with `&argv[1]`.

## How it works

- Access to systemd socket is restricted to `shidle` group (the Makefile adds it).
- The daemon (through systemd socket activation only) ensures that the cgroup exists and has `cpu.idle=1`.
- When a client connects, the daemon retrieves the PID of the connecting process.
- The daemon moves the client process into the cgroup.
- Once the operation completes, the daemon sends a single byte over the socket: `Y` on success or `N` on failure.

The client waits for the response before executing the requested command or launching the default shell.

## Installation

Build dependencies:

- `make`
- `cc`
- `pkg-config`
- `libsystemd`

The Makefile requires root privileges to install files into system directories and configure systemd.

Add your user to `shidle` group and relogin:

```
sudo usermod -aG shidle "$USER"
```
