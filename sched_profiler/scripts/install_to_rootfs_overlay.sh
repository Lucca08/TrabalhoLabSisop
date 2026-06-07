#!/bin/bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
ROOT_DIR="$(cd "$SCRIPT_DIR/../.." && pwd)"
BIN="$SCRIPT_DIR/../sched_profiler"
DESTDIR="$ROOT_DIR/rootfs_overlay/usr/bin"

if [ ! -x "$BIN" ]; then
    echo "Binary $BIN not found or not executable. Build first: cd $(dirname "$BIN") && make" >&2
    exit 1
fi

mkdir -p "$DESTDIR"
cp -a "$BIN" "$DESTDIR/"
chmod 755 "$DESTDIR/$(basename "$BIN")"

SCRIPT_SRC="$SCRIPT_DIR/trace_target_record.sh"
SCRIPT_DESTDIR="$ROOT_DIR/rootfs_overlay/root"
mkdir -p "$SCRIPT_DESTDIR"
cp -a "$SCRIPT_SRC" "$SCRIPT_DESTDIR/"
chmod 755 "$SCRIPT_DESTDIR/$(basename "$SCRIPT_SRC")"

echo "Copied $BIN -> $DESTDIR/"
echo "Copied $SCRIPT_SRC -> $SCRIPT_DESTDIR/"
echo "Now rebuild your image with Buildroot (from workspace root):"
echo "  make -C /workspaces/Sisop"
echo "Or rebuild just the rootfs as your project requires. After rebuild start QEMU (see scripts/run_qemu_with_smp.sh)"
