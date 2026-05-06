#!/usr/bin/env python3
import json
import time
import os
import socket
import fcntl
import struct
from http.server import BaseHTTPRequestHandler, HTTPServer
from datetime import datetime

# --- Implementação das Funções --- #

def get_datetime():
    return datetime.now().strftime("%Y-%m-%d %H:%M:%S")

def get_uptime():
    try:
        with open('/proc/uptime', 'r') as f:
            uptime_seconds = float(f.readline().split()[0])
            return int(uptime_seconds)
    except Exception:
        return 0

def get_cpu_info():
    cpu_info = {"model": "Desconhecido", "speed_mhz": 0, "usage_percent": 0.0}
    
    try:
        with open('/proc/cpuinfo', 'r') as f:
            for line in f:
                if line.startswith('model name'):
                    cpu_info["model"] = line.split(':')[1].strip()
                elif line.startswith('cpu MHz'):
                    cpu_info["speed_mhz"] = int(float(line.split(':')[1].strip()))
    except Exception:
        pass

    try:
        def read_cpu_stat():
            with open('/proc/stat', 'r') as f:
                stats = f.readline().split()[1:]
                stats = [int(x) for x in stats]
                idle = stats[3] + stats[4]
                total = sum(stats)
                return idle, total

        idle1, total1 = read_cpu_stat()
        time.sleep(0.1)
        idle2, total2 = read_cpu_stat()

        total_delta = total2 - total1
        idle_delta = idle2 - idle1
        if total_delta > 0:
            usage = 100.0 * (1.0 - (idle_delta / total_delta))
            cpu_info["usage_percent"] = round(usage, 2)
    except Exception:
        pass

    return cpu_info

def get_memory_info():
    mem_info = {"total_mb": 0, "used_mb": 0}
    try:
        with open('/proc/meminfo', 'r') as f:
            lines = f.readlines()
            mem_total = 0
            mem_free = 0
            buffers = 0
            cached = 0
            for line in lines:
                parts = line.split()
                if line.startswith("MemTotal:"):
                    mem_total = int(parts[1])
                elif line.startswith("MemFree:"):
                    mem_free = int(parts[1])
                elif line.startswith("Buffers:"):
                    buffers = int(parts[1])
                elif line.startswith("Cached:"):
                    cached = int(parts[1])
            
            mem_info["total_mb"] = mem_total // 1024
            used_kb = mem_total - mem_free - buffers - cached
            mem_info["used_mb"] = used_kb // 1024
    except Exception:
        pass
    return mem_info

def get_os_version():
    try:
        with open('/proc/version', 'r') as f:
            return f.readline().strip()
    except Exception:
        return "Desconhecido"

def get_process_list():
    processes = []
    try:
        for pid in os.listdir('/proc'):
            if pid.isdigit():
                try:
                    with open(f'/proc/{pid}/comm', 'r') as f:
                        name = f.readline().strip()
                        processes.append({"pid": int(pid), "name": name})
                except Exception:
                    continue
    except Exception:
        pass
    return processes

def get_disks():
    disks = []
    try:
        sys_block_path = '/sys/block'
        for dev in os.listdir(sys_block_path):
            if not dev.startswith('loop') and not dev.startswith('ram'):
                try:
                    with open(f'{sys_block_path}/{dev}/size', 'r') as f:
                        sectors = int(f.readline().strip())
                        size_mb = (sectors * 512) // (1024 * 1024)
                        if size_mb > 0:
                            disks.append({"device": f"/dev/{dev}", "size_mb": size_mb})
                except Exception:
                    continue
    except Exception:
        pass
    return disks

def get_usb_devices():
    usb_devices = []
    try:
        usb_path = '/sys/bus/usb/devices'
        if os.path.exists(usb_path):
            for dev in os.listdir(usb_path):
                if os.path.exists(f'{usb_path}/{dev}/product'):
                    try:
                        with open(f'{usb_path}/{dev}/manufacturer', 'r') as f_manuf, \
                             open(f'{usb_path}/{dev}/product', 'r') as f_prod:
                            manufacturer = f_manuf.readline().strip()
                            product = f_prod.readline().strip()
                            desc = f"{manufacturer} {product}".strip()
                            usb_devices.append({"port": dev, "description": desc})
                    except Exception:
                        continue
    except Exception:
        pass
    return usb_devices

def get_network_adapters():
    adapters = []
    try:
        def get_ip_address(ifname):
            try:
                s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
                ip = socket.inet_ntoa(fcntl.ioctl(
                    s.fileno(),
                    0x8915,
                    struct.pack('256s', ifname[:15].encode('utf-8'))
                )[20:24])
                return ip
            except Exception:
                return "0.0.0.0"

        net_path = '/sys/class/net'
        for interface in os.listdir(net_path):
            if interface != "lo":
                ip_addr = get_ip_address(interface)
                adapters.append({"interface": interface, "ip_address": ip_addr})
    except Exception:
        pass
    return adapters

# --- Servidor HTTP --- #
class StatusHandler(BaseHTTPRequestHandler):
    def do_GET(self):
        if self.path != "/status":
            self.send_response(404)
            self.end_headers()
            self.wfile.write(b"Not Found")
            return

        response = {
            "datetime": get_datetime(),
            "uptime_seconds": get_uptime(),
            "cpu": get_cpu_info(),
            "memory": get_memory_info(),
            "os_version": get_os_version(),
            "processes": get_process_list(),
            "disks": get_disks(),
            "usb_devices": get_usb_devices(),
            "network_adapters": get_network_adapters()
        }

        data = json.dumps(response, indent=2).encode()
        self.send_response(200)
        self.send_header("Content-Type", "application/json")
        self.send_header("Content-Length", str(len(data)))
        self.end_headers()
        self.wfile.write(data)

def run_server(port=8080):
    print(f"Servidor disponivel em http://0.0.0.0:{port}/status")
    server = HTTPServer(("0.0.0.0", port), StatusHandler)
    server.serve_forever()

if __name__ == "__main__":
    run_server()