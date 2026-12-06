#!/usr/bin/env python3
"""GripGuru LIVE dashboard: receive ESP32 packets over Wi-Fi and plot them in a browser.

Put the laptop and the ESP32 on the same hotspot, then run from the project root:
    python live/gripguru_live.py
and open http://localhost:8000 . Standard library only: no pip install needed.

The ESP32 broadcasts a beacon every 2 s; this script finds it automatically and
subscribes. If your hotspot blocks broadcasts, give the address directly:
    python live/gripguru_live.py --host gripguru.local      (or the ESP32's IP)

Offline analysis of downloaded LittleFS logs is unchanged (analysis/analyze.py).
"""
import argparse
import csv
import json
import socket
import threading
import time
from collections import deque
from datetime import datetime, timezone
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
from urllib.parse import urlparse

ESP_PORT = 4210          # ESP32 listens for GG_SUBSCRIBE here
LISTEN_PORT = 4211       # we receive beacons and data here
SUBSCRIBE_EVERY_S = 2.0
LINK_TIMEOUT_S = 6.0     # no packet for this long -> go back to searching
HISTORY_S = 600          # keep 10 minutes in memory (~6000 samples at 10 Hz)

HERE = Path(__file__).resolve().parent
STATIC_DIR = HERE / "static"
STATIC_FILES = {"/": "index.html", "/index.html": "index.html",
                "/app.js": "app.js", "/style.css": "style.css"}
CONTENT_TYPES = {".html": "text/html; charset=utf-8", ".js": "text/javascript; charset=utf-8",
                 ".css": "text/css; charset=utf-8"}

# Same column layout as analysis/capture_serial.py, so analyze.py reads recordings directly.
COLUMNS = ["received_utc", "seq", "time_ms", "emg_adc", "force_N",
           "target_N", "force_valid", "on_target", "hold_complete"]


def parse_packet(line):
    """Validate one 'GG,seq,time_ms,emg,force_dN,target_dN,valid,on,done' line (same rules as firmware)."""
    parts = line.strip().split(",")
    if len(parts) != 9 or parts[0] != "GG":
        return None
    try:
        seq, time_ms, emg, force_dN, target_dN, valid, on, done = map(int, parts[1:])
    except ValueError:
        return None
    if (not 0 <= seq <= 0xFFFFFFFF or not 0 <= time_ms <= 0xFFFFFFFF or
            not 0 <= emg <= 1023 or not 0 <= target_dN <= 1000 or
            valid not in (0, 1) or on not in (0, 1) or done not in (0, 1)):
        return None
    if (valid == 0 and force_dN != -1) or (valid == 1 and force_dN < 0):
        return None
    if on == 1 and (not valid or not target_dN):
        return None
    return {"seq": seq, "time_ms": time_ms, "emg": emg,
            "force": round(force_dN / 10, 1) if valid else None,
            "target": round(target_dN / 10, 1), "valid": valid, "on": on, "done": done}


class LiveState:
    """Thread-safe store of received samples plus link statistics."""

    def __init__(self, max_samples):
        self.cond = threading.Condition()
        self.samples = deque(maxlen=max_samples)
        self.next_index = 0
        self.generation = 0          # bumps on Clear so browsers reset
        self.esp_ip = None
        self.last_rx = None          # monotonic time of last data packet
        self.last_hello = None
        self._reset_stats()
        self.record_file = None
        self.record_writer = None
        self.record_path = None
        self.record_count = 0

    def _reset_stats(self):
        self.t0 = None
        self.prev = None
        self.received = 0
        self.lost = 0
        self.resets = 0

    # ---- data in -------------------------------------------------------
    def add(self, s):
        now = time.monotonic()
        with self.cond:
            prev = self.prev
            if prev is not None and s["seq"] == prev["seq"] and s["time_ms"] == prev["time_ms"]:
                return                                   # duplicate datagram
            if self.t0 is None:
                self.t0 = now
            host_x = now - self.t0
            if prev is None or s["time_ms"] <= prev["time_ms"]:
                if prev is not None:
                    self.resets += 1                     # ATmega restarted (time_ms went back)
                x = host_x
            else:
                gap = s["seq"] - prev["seq"]
                if gap > 1:
                    self.lost += gap - 1
                # Use the device clock for spacing (no Wi-Fi jitter); re-anchor if it drifts.
                x = prev["x"] + (s["time_ms"] - prev["time_ms"]) / 1000
                if abs(x - host_x) > 5:
                    x = host_x
            s["x"] = round(x, 3)
            s["i"] = self.next_index
            self.next_index += 1
            self.prev = s
            self.received += 1
            self.last_rx = now
            self.samples.append(s)
            if self.record_writer:
                self.record_writer.writerow({
                    "received_utc": datetime.now(timezone.utc).isoformat(timespec="milliseconds"),
                    "seq": s["seq"], "time_ms": s["time_ms"], "emg_adc": s["emg"],
                    "force_N": "" if s["force"] is None else s["force"],
                    "target_N": s["target"], "force_valid": s["valid"],
                    "on_target": s["on"], "hold_complete": s["done"]})
                self.record_count += 1
                if self.record_count % 10 == 0:
                    self.record_file.flush()
            self.cond.notify_all()

    # ---- controls ------------------------------------------------------
    def clear(self):
        with self.cond:
            self.samples.clear()
            self._reset_stats()
            self.generation += 1
            self.cond.notify_all()

    def start_recording(self, directory):
        with self.cond:
            if self.record_file:
                return
            directory.mkdir(parents=True, exist_ok=True)
            self.record_path = directory / datetime.now().strftime("live_%Y%m%d_%H%M%S.csv")
            self.record_file = self.record_path.open("w", newline="", encoding="utf-8")
            self.record_writer = csv.DictWriter(self.record_file, fieldnames=COLUMNS)
            self.record_writer.writeheader()
            self.record_count = 0

    def stop_recording(self):
        with self.cond:
            if self.record_file:
                self.record_file.close()
            self.record_file = self.record_writer = None

    # ---- data out ------------------------------------------------------
    def connected(self):
        return self.last_rx is not None and time.monotonic() - self.last_rx < LINK_TIMEOUT_S

    def status(self):
        expected = self.received + self.lost
        return {
            "connected": self.connected(),
            "esp_ip": self.esp_ip,
            "received": self.received,
            "lost": self.lost,
            "loss_pct": round(100 * self.lost / expected, 1) if expected else 0.0,
            "resets": self.resets,
            "recording": self.record_file is not None,
            "record_path": str(self.record_path) if self.record_path else None,
            "record_count": self.record_count,
            "generation": self.generation,
        }

    def since(self, last_index):
        out = []
        for s in reversed(self.samples):
            if s["i"] <= last_index:
                break
            out.append(s)
        out.reverse()
        return out


def network_loop(state, host, stop):
    """Receive beacons/data on UDP 4211 and keep the ESP32 subscription alive."""
    sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    sock.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
    sock.setsockopt(socket.SOL_SOCKET, socket.SO_BROADCAST, 1)
    sock.bind(("0.0.0.0", LISTEN_PORT))
    sock.settimeout(0.25)
    fixed_ip = None
    last_sub = 0.0
    warned = False

    def subscribe(ip):
        try:
            sock.sendto(b"GG_SUBSCRIBE\n", (ip, ESP_PORT))
        except OSError:
            pass

    while not stop.is_set():
        now = time.monotonic()
        if now - last_sub >= SUBSCRIBE_EVERY_S:
            last_sub = now
            if host and fixed_ip is None:
                try:
                    fixed_ip = socket.gethostbyname(host)
                    state.esp_ip = fixed_ip
                except OSError:
                    if not warned:
                        print(f"Cannot resolve {host!r} yet; retrying. Try the ESP32's IP address instead.")
                        warned = True
            if fixed_ip:
                subscribe(fixed_ip)
            else:
                if state.esp_ip:
                    subscribe(state.esp_ip)
                if not state.connected():
                    subscribe("255.255.255.255")   # fallback discovery if beacons are blocked
        try:
            data, addr = sock.recvfrom(2048)
        except socket.timeout:
            continue
        except OSError:
            continue
        ip = addr[0]
        if fixed_ip and ip != fixed_ip:
            continue
        for line in data.decode("ascii", errors="replace").splitlines():
            if line.startswith("GG_BEACON") or line.startswith("GG_HELLO"):
                if state.esp_ip != ip and not state.connected():
                    print(f"Found GripGuru at {ip}")
                    state.esp_ip = ip
                    subscribe(ip)
                if line.startswith("GG_HELLO"):
                    state.last_hello = time.monotonic()
            elif line.startswith("GG,"):
                if state.esp_ip is None:
                    state.esp_ip = ip
                if ip != state.esp_ip:
                    continue                         # ignore a second device
                sample = parse_packet(line)
                if sample:
                    state.add(sample)
    try:
        for ip in {fixed_ip, state.esp_ip} - {None}:
            sock.sendto(b"GG_UNSUBSCRIBE\n", (ip, ESP_PORT))
    except OSError:
        pass
    sock.close()


def make_handler(state, config, record_dir):
    class Handler(BaseHTTPRequestHandler):
        def log_message(self, fmt, *args):   # keep the console quiet
            pass

        def _json(self, obj, code=200):
            body = json.dumps(obj).encode()
            self.send_response(code)
            self.send_header("Content-Type", "application/json")
            self.send_header("Content-Length", str(len(body)))
            self.send_header("Cache-Control", "no-store")
            self.end_headers()
            self.wfile.write(body)

        def do_GET(self):
            path = urlparse(self.path).path
            if path in STATIC_FILES:
                file = STATIC_DIR / STATIC_FILES[path]
                body = file.read_bytes()
                self.send_response(200)
                self.send_header("Content-Type", CONTENT_TYPES[file.suffix])
                self.send_header("Content-Length", str(len(body)))
                self.send_header("Cache-Control", "no-store")
                self.end_headers()
                self.wfile.write(body)
            elif path == "/api/config":
                self._json(config)
            elif path == "/api/status":
                with state.cond:
                    self._json(state.status())
            elif path == "/events":
                self._events()
            else:
                self._json({"error": "not found"}, 404)

        def do_POST(self):
            path = urlparse(self.path).path
            length = int(self.headers.get("Content-Length") or 0)
            if length:
                self.rfile.read(length)
            if path == "/api/clear":
                state.clear()
            elif path == "/api/record/start":
                state.start_recording(record_dir)
                print(f"Recording -> {state.record_path}")
            elif path == "/api/record/stop":
                state.stop_recording()
                print(f"Stopped recording: {state.record_count} rows in {state.record_path}")
            else:
                self._json({"error": "not found"}, 404)
                return
            with state.cond:
                self._json(state.status())

        def _events(self):
            """Server-Sent Events: a batch of new samples + status about 10x per second."""
            self.send_response(200)
            self.send_header("Content-Type", "text/event-stream")
            self.send_header("Cache-Control", "no-store")
            self.send_header("Connection", "keep-alive")
            self.end_headers()
            last = -1
            generation = None
            try:
                while True:
                    with state.cond:
                        state.cond.wait(timeout=1.0)
                        if generation != state.generation:
                            generation = state.generation
                            last = -1
                        batch = state.since(last)
                        if batch:
                            last = batch[-1]["i"]
                        status = state.status()
                    msg = json.dumps({"status": status, "samples": batch}, separators=(",", ":"))
                    self.wfile.write(f"data: {msg}\n\n".encode())
                    self.wfile.flush()
                    time.sleep(0.08)             # batch ~1 sample per message at 10 Hz
            except (BrokenPipeError, ConnectionResetError, ConnectionAbortedError, OSError):
                return

    return Handler


def main():
    p = argparse.ArgumentParser(description="GripGuru live Wi-Fi dashboard")
    p.add_argument("--host", help="ESP32 address (e.g. gripguru.local or 172.20.10.5). "
                                  "Default: find it automatically from its beacon.")
    p.add_argument("--port", type=int, default=8000, help="Web page port (default 8000)")
    p.add_argument("--share", action="store_true",
                   help="Let other devices on the hotspot (e.g. audience phones) open the page")
    p.add_argument("--record", action="store_true", help="Start recording a CSV immediately")
    p.add_argument("--record-dir", type=Path, default=HERE / "recordings")
    p.add_argument("--emg-vref", type=float, default=5.0,
                   help="ATmega ADC reference voltage; measure AVCC for best accuracy (default 5.0)")
    args = p.parse_args()

    config = {"emg_vref": args.emg_vref, "adc_counts": 1024, "target_tolerance_N": 5.0,
              "hold_goal_s": 5.0}
    state = LiveState(max_samples=HISTORY_S * 10)
    if args.record:
        state.start_recording(args.record_dir)
        print(f"Recording -> {state.record_path}")
    stop = threading.Event()
    net = threading.Thread(target=network_loop, args=(state, args.host, stop), daemon=True)
    net.start()

    bind = "0.0.0.0" if args.share else "127.0.0.1"
    server = ThreadingHTTPServer((bind, args.port), make_handler(state, config, args.record_dir))
    server.daemon_threads = True
    print(f"GripGuru live dashboard: http://localhost:{args.port}")
    if args.share:
        print("Shared on the hotspot: others can open http://<this laptop's IP>:"
              f"{args.port}")
    print("Waiting for the ESP32 (same Wi-Fi/hotspot)... Ctrl+C to stop.")
    try:
        server.serve_forever()
    except KeyboardInterrupt:
        pass
    finally:
        stop.set()
        state.stop_recording()
        server.server_close()
        net.join(timeout=1)
        print("Stopped.")


if __name__ == "__main__":
    main()
