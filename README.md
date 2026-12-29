# shidle — run commands with reduced CPU scheduling priority.

Usage:
```text
shidle [OPTIONS] COMMAND [ARGUMENTS...]
```

Modes:
```text
(default)       Use SCHED_IDLE scheduling policy.
--sched         Use SCHED_IDLE scheduling policy.
--cgroup        Place the process in a cgroup with cpu.idle=1.
--both          Apply both SCHED_IDLE and cgroup cpu.idle=1.
```

Options:
```text
-h, --help      Show this help message and exit.
-v, --version   Show version information and exit.
```

Examples:
```bash
# Run with SCHED_IDLE (default)
shidle make -j8

# Run with SCHED_IDLE explicitly
shidle --sched ./heavy-workload

# Run in an idle cgroup
shidle --cgroup python3 script.py

# Apply both scheduling policies
shidle --both ./cpu-intensive-task
```

Notes:
- SCHED_IDLE is applied to the calling thread before executing the target command.
- Child processes inherit the scheduling policy.
- The scheduling policy persists across execve().
- Cgroup mode places the process in a cgroup configured with cpu.idle=1.
- Cgroup mode requires the shidled helper and appropriate permissions.
- SCHED_IDLE does not impose a CPU usage limit or guarantee a fixed CPU share.

Only one execution mode can be specified.

## How it works

### Mode 1

- Sets its scheduling policy to IDLE. That's all.

### Mode 2

- Access to systemd socket is restricted to `shidle` group (the Makefile adds it).
- The daemon (through systemd socket activation only) ensures that the cgroup exists and has `cpu.idle=1`.
- When a client connects, the daemon retrieves the PID of the connecting process.
- The daemon moves the client process into the cgroup.
- Once the operation completes, the daemon sends a single byte over the socket: `Y` on success or `N` on failure.

The client waits for the response before executing the requested command or launching the default shell.

## Installation

Short answer:

```
curl -fsSL https://raw.githubusercontent.com/decatile/shidle/main/install.sh | sh
```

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
