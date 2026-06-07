#!/bin/bash
set -euo pipefail

CPUS=${1:-1}
ROOT_DIR="$(cd "$(dirname "$0")/../.." && pwd)"

QEMU_CMD=(sudo qemu-system-i386 \
    -device e1000,netdev=eth0,mac=aa:bb:cc:dd:ee:ff \
    -netdev tap,id=eth0,script="$ROOT_DIR/custom-scripts/qemu-ifup" \
    -kernel "$ROOT_DIR/output/images/bzImage" \
    -hda "$ROOT_DIR/output/images/rootfs.ext2" \
    -nographic \
    -append "console=ttyS0 root=/dev/sda" \
    --smp "cpus=${CPUS}")

echo "Running QEMU with ${CPUS} CPU(s)..."
"${QEMU_CMD[@]}"
