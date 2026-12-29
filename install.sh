#!/bin/sh

set -eu

REPO="https://github.com/decatile/shidle.git"

say() {
    printf '%s\n' "$*"
}

ask() {
    printf '%s [y/N] ' "$1" > /dev/tty || return 1
    IFS= read -r answer < /dev/tty || return 1

    case "$answer" in
        y|Y|yes|YES) return 0 ;;
        *) return 1 ;;
    esac
}

for cmd in git make cc pkg-config; do
    if ! command -v "$cmd" >/dev/null 2>&1; then
        say "Error: required command not found: $cmd"
        exit 1
    fi
done

if ! pkg-config --exists libsystemd; then
    say "Error: libsystemd development files are required."
    say "Install libsystemd-dev (Debian/Ubuntu) or systemd-devel (Fedora)."
    exit 1
fi

WORKDIR=$(mktemp -d "${TMPDIR:-/tmp}/shidle.XXXXXX")
trap 'rm -rf "$WORKDIR"' EXIT

say "Cloning shidle..."
git clone --depth 1 "$REPO" "$WORKDIR/src"

say "Building shidle..."
make -C "$WORKDIR/src" compile

say ""
say "Build completed successfully."

if ask "Do you want to install shidle into system directories?"; then
    if ! command -v sudo >/dev/null 2>&1; then
        say "Error: sudo is required for system installation."
        exit 1
    fi

    say "Installing binaries..."
    sudo make -C "$WORKDIR/src" install

    if ask "Do you want to configure and enable systemd socket activation?"; then
        say "Configuring systemd..."
        sudo make -C "$WORKDIR/src" configure
    else
        say "Skipping systemd configuration."
    fi

    say ""
    say "shidle installed successfully."
else
    mkdir -p ./bin
    cp "$WORKDIR/src/shidle" ./bin/shidle
    cp "$WORKDIR/src/shidled" ./bin/shidled

    say ""
    say "System installation skipped."
    say "Binaries copied to ./bin/"
fi

if getent group shidle >/dev/null 2>&1; then
    if id -nG "$USER" | tr ' ' '\n' | grep -Fxq shidle; then
        say "User $USER is already a member of the shidle group."
    else
        if ask "Do you want to add user $USER to the shidle group?"; then
            sudo usermod -aG shidle "$USER"
            say "User added to shidle group."
            say "Log out and log back in for the group membership to take effect."
        fi
    fi
fi
