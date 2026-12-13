#!/usr/bin/env python3
"""Bridge host test commands to flowOS's second QEMU serial port.

QEMU's chardev TCP server accepts a single serial client. This process keeps
that connection alive and re-exposes it on a second localhost port so individual
`vmctl` invocations can connect and disconnect freely.
"""
import socket, sys, time

qemu_port = int(sys.argv[1]) if len(sys.argv) > 1 else 4488
listen_port = int(sys.argv[2]) if len(sys.argv) > 2 else 4489
qemu = None
for _ in range(200):
    try:
        qemu = socket.create_connection(("127.0.0.1", qemu_port), timeout=0.5)
        qemu.settimeout(0.5)
        break
    except OSError:
        time.sleep(0.1)
if qemu is None:
    sys.exit(1)
qemu.setblocking(False)
srv = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
srv.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
srv.bind(("127.0.0.1", listen_port))
srv.listen(8)
srv.settimeout(0.25)
while True:
    try:
        client, _ = srv.accept()
        client.settimeout(1.0)
        data = b""
        while True:
            try:
                chunk = client.recv(4096)
            except socket.timeout:
                break
            if not chunk:
                break
            data += chunk
        client.close()
        if data:
            try:
                qemu.sendall(data)
            except OSError:
                pass
    except socket.timeout:
        pass
    # Drain guest output so the serial queue cannot fill.
    try:
        while qemu.recv(4096):
            pass
    except BlockingIOError:
        pass
    except OSError:
        break
