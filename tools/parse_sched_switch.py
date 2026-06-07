#!/usr/bin/env python3
"""
Parse a report from trace-cmd (or run trace-cmd report -i trace.dat) and count sched_switch 'next_pid' occurrences per PID.
Usage: parse_sched_switch.py trace.dat /path/to/pid_map.txt
Outputs a simple report mapping PID->char->count
"""
import sys
import re
import subprocess
from collections import Counter

if len(sys.argv) < 2:
    print("Usage: parse_sched_switch.py TRACE_DAT [PID_MAP_FILE]")
    sys.exit(1)

tracefile = sys.argv[1]
pidmapfile = sys.argv[2] if len(sys.argv) > 2 else None

# produce textual report from trace.dat if it's a .dat file
if tracefile.endswith('.dat'):
    try:
        proc = subprocess.run(['trace-cmd', 'report', '-i', tracefile], check=True, stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, text=True)
        report = proc.stdout
    except Exception as e:
        print(f"Erro gerando report via trace-cmd: {e}")
        sys.exit(2)
else:
    with open(tracefile, 'r', encoding='utf-8', errors='ignore') as f:
        report = f.read()

# parse pid map if provided
pid2char = {}
if pidmapfile:
    try:
        with open(pidmapfile, 'r') as f:
            for line in f:
                line=line.strip()
                if not line: continue
                parts = line.split()
                if len(parts) >= 2:
                    pid = int(parts[0])
                    ch = parts[1]
                    pid2char[pid] = ch
    except Exception as e:
        print(f"Aviso: não consegui ler pid_map: {e}")

# regex to capture next_pid=NUMBER
next_re = re.compile(r'next_pid=(\d+)')
counts = Counter()
for m in next_re.finditer(report):
    pid = int(m.group(1))
    counts[pid] += 1

print("Sched_switch counts (next_pid occurrences):")
for pid, cnt in counts.most_common():
    ch = pid2char.get(pid, '?')
    print(f"PID {pid} ({ch}) => {cnt}")

# also print mapping for pids in pidmap that had zero counts
if pid2char:
    for pid, ch in pid2char.items():
        if pid not in counts:
            print(f"PID {pid} ({ch}) => 0")
