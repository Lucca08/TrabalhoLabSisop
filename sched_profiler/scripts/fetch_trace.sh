#!/bin/bash
# Monta output/images/rootfs.ext2, copia /root/trace.dat (e /root/pid_map.txt quando disponível) e desmonta.
# Uso: fetch_trace.sh [IMAGE_PATH] [DEST]
#   Se DEST for um diretório, copia para DEST/trace.dat e DEST/pid_map.txt.
#   Se DEST for um arquivo, copia o trace para o arquivo e o pid_map para o mesmo diretório.
set -euo pipefail
IMAGE=${1:-../../output/images/rootfs.ext2}
DEST=${2:-.}
MT=/mnt/trace_mount

if [ ! -f "$IMAGE" ]; then
    echo "Imagem $IMAGE não encontrada." >&2
    exit 1
fi

if [ -d "$DEST" ]; then
    OUT_TRACE="$DEST/trace.dat"
    OUT_PID_MAP="$DEST/pid_map.txt"
else
    OUT_TRACE="$DEST"
    OUT_PID_MAP="$(dirname "$DEST")/pid_map.txt"
fi

sudo mkdir -p "$MT"
sudo mount -o loop "$IMAGE" "$MT"
if [ -f "$MT/root/trace.dat" ]; then
    sudo cp -a "$MT/root/trace.dat" "$OUT_TRACE"
    echo "Copiado $MT/root/trace.dat -> $OUT_TRACE"
else
    echo "Arquivo /root/trace.dat não encontrado na imagem." >&2
fi
if [ -f "$MT/root/pid_map.txt" ]; then
    sudo cp -a "$MT/root/pid_map.txt" "$OUT_PID_MAP"
    echo "Copiado $MT/root/pid_map.txt -> $OUT_PID_MAP"
else
    echo "Aviso: /root/pid_map.txt não encontrado na imagem." >&2
fi
sudo umount "$MT"
