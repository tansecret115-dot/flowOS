#!/usr/bin/env python3
"""Small QMP controller for headless flowOS VM testing.

Commands: start [720p|480p], shot <file.ppm>, tap <x> <y>, key <qcode>,
          text <string>, sleep <sec>, quit, status.
Coordinates are in the logical 720x1280 guest screen space. The physical boot
mode defaults to 720p and can be selected with `start 480p` or FLOWOS_MODE.
"""
import json, os, socket, subprocess, sys, time

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
TMP = os.path.join(ROOT, ".tmp")
SOCK = ("127.0.0.1", 4477)
QMP_LOG = os.path.join(ROOT, "vm", "logs", "qmp.log")
SERIAL = os.path.join(ROOT, "vm", "logs", "serial.log")
PIDFILE = os.path.join(TMP, "qemu.pid")


def qmp_connect(wait=10):
    end = time.time() + wait
    while time.time() < end:
        try:
            s = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
            s.connect(SOCK)
            s.settimeout(30)
            f = s.makefile("rwb", buffering=0)
            f.readline()
            f.write(b'{"execute":"qmp_capabilities"}\n')
            json.loads(f.readline())
            return s, f
        except (FileNotFoundError, ConnectionRefusedError, OSError):
            time.sleep(0.1)
    raise SystemExit("QMP socket not available")


def cmd(f, name, args=None):
    req = {"execute": name}
    if args is not None:
        req["arguments"] = args
    f.write((json.dumps(req) + "\n").encode())
    while True:
        line = f.readline()
        if not line:
            raise SystemExit("QMP closed")
        resp = json.loads(line)
        if "return" in resp or "error" in resp:
            return resp


def start(mode=None):
    if mode not in (None, "720p", "480p"):
        raise SystemExit("display mode must be 720p or 480p")
    os.makedirs(os.path.join(ROOT, "vm", "logs"), exist_ok=True)
    runner = os.path.join(ROOT, "tools", "vm_runner.sh")
    env = os.environ.copy()
    if mode:
        env["FLOWOS_MODE"] = mode
    p = subprocess.Popen(["unshare", "-Ur", "-m", "bash", runner],
                         stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL,
                         start_new_session=True, env=env)
    print(f"started flowOS VM runner pid {p.pid} ({mode or env.get('FLOWOS_MODE') or '720p'})")
    qmp_connect(wait=20)
    print("QMP ready")

_vnc = None

def _vnc_conn():
    global _vnc
    if _vnc:
        return _vnc
    s = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    s.settimeout(5)
    s.connect(("127.0.0.1", 5909))
    def rx(n):
        buf = b""
        while len(buf) < n:
            chunk = s.recv(n - len(buf))
            if not chunk:
                raise OSError("VNC closed")
            buf += chunk
        return buf
    ver = rx(12)
    s.sendall(b"RFB 003.008\n")
    ntypes = rx(1)[0]
    types = rx(ntypes)
    if 1 not in types:
        raise OSError("VNC requires unsupported auth")
    s.sendall(bytes([1]))
    sec = int.from_bytes(rx(4), "big")
    if sec != 0:
        raise OSError("VNC auth failed")
    s.sendall(b"\x01")
    head = rx(24)
    _vnc = s
    return s

def vnc_pointer(x, y, mask):
    s = _vnc_conn()
    s.sendall(bytes([5, mask & 0xff, (int(x) >> 8) & 0xff, int(x) & 0xff,
                     (int(y) >> 8) & 0xff, int(y) & 0xff]))

def vnc_tap(x, y):
    vnc_pointer(x, y, 0)
    time.sleep(0.05)
    vnc_pointer(x, y, 1)
    time.sleep(0.12)
    vnc_pointer(x, y, 0)
    time.sleep(0.08)

def vnc_drag(x1, y1, x2, y2, steps=20, hold=0.02):
    vnc_pointer(x1, y1, 0)
    time.sleep(0.05)
    vnc_pointer(x1, y1, 1)
    for i in range(1, steps + 1):
        x = x1 + (x2 - x1) * i / steps
        y = y1 + (y2 - y1) * i / steps
        vnc_pointer(x, y, 1)
        time.sleep(hold)
    vnc_pointer(x2, y2, 0)
    time.sleep(0.08)

def vsend(line):
    for _ in range(30):
        try:
            s = socket.create_connection(("127.0.0.1", 4489), timeout=0.5)
            s.sendall((line + "\n").encode())
            s.close()
            return
        except OSError:
            time.sleep(0.1)
    raise SystemExit("virtual input bridge unavailable")

def tap(x, y):
    vsend(f"TAP {int(x)} {int(y)}")
    time.sleep(0.35)

def drag(x1, y1, x2, y2, steps=20, hold=0.02):
    dur = max(120, int(steps * hold * 1000))
    vsend(f"DRAG {int(x1)} {int(y1)} {int(x2)} {int(y2)} {dur}")
    time.sleep(dur / 1000.0 + 0.35)

def key(qcode):
    s, f = qmp_connect()
    for down in (True, False):
        cmd(f, "input-send-event", {"events": [
            {"type": "key", "data": {"down": down, "key": {"type": "qcode", "data": qcode}}}]})
        time.sleep(0.03)
    f.close()
    s.close()


def text(t):
    m = {" ": "spc", ".": "dot", "-": "minus", "/": "slash", ":": "shift-;",
         "_": "shift-minus", "@": "shift-2", ",": "comma"}
    for ch in t:
        if ch.isupper():
            key("shift")
        key(m.get(ch, ch.lower()))
        time.sleep(0.015)


def shot(path):
    s, f = qmp_connect()
    r = cmd(f, "screendump", {"filename": path})
    try:
        f.close()
        s.close()
    except OSError:
        pass
    if "error" in r: raise SystemExit(r["error"])
    print(path)


def quit_vm():
    try:
        s, f = qmp_connect(wait=3)
        cmd(f, "quit")
        try:
            f.close()
            s.close()
        except OSError:
            pass
    except (SystemExit, OSError):
        pass


def main():
    if len(sys.argv) < 2:
        print(__doc__); return
    c = sys.argv[1]
    if c == "start": start(sys.argv[2] if len(sys.argv) > 2 else None)
    elif c == "shot": shot(sys.argv[2])
    elif c == "tap": tap(float(sys.argv[2]), float(sys.argv[3]))
    elif c == "drag": drag(*map(float, sys.argv[2:6]))
    elif c == "key": key(sys.argv[2])
    elif c == "text": text(sys.argv[2])
    elif c == "sleep": time.sleep(float(sys.argv[2]))
    elif c == "quit": quit_vm()
    else: raise SystemExit("unknown command")

if __name__ == "__main__":
    main()
