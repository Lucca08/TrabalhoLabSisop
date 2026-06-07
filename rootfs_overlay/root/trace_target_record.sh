#!/bin/sh
# Uso: trace_target_record.sh [DURATION_SECONDS]
# Se DURATION_SECONDS for fornecido, roda por esse tempo; caso contrário deixa em foreground até Ctrl+C.
set -euo pipefail
DUR=${1:-}
OUT=/root/trace.dat

if ! command -v trace-cmd >/dev/null 2>&1; then
    echo "trace-cmd não encontrado no target." >&2
    exit 1
fi

if [ -n "$DUR" ]; then
    echo "Gravando trace sched_switch por $DUR segundos -> $OUT"
    trace-cmd record -e sched:sched_switch -o "$OUT" sleep "$DUR"
else
    echo "Gravando trace sched_switch (CTRL+C para parar) -> $OUT"
    trace-cmd record -e sched:sched_switch -o "$OUT"
fi

echo "Trace salvo em $OUT"
