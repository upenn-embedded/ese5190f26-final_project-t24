#!/usr/bin/env python3
"""Download persistent GripGuru LittleFS log from ESP32 over USB AFTER electrodes are disconnected."""
import argparse
import csv
from pathlib import Path
from capture_serial import COLUMNS, parse_packet


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--port", required=True, help="ESP32 USB serial COM port")
    p.add_argument("--out", required=True, help="Output CSV file")
    p.add_argument("--baud", type=int, default=115200)
    p.add_argument("--timeout", type=float, default=30.0, help="Seconds to await dump start")
    args = p.parse_args()
    try:
        import serial
    except ImportError as exc:
        raise SystemExit("pip install pyserial") from exc
    out = Path(args.out)
    out.parent.mkdir(parents=True, exist_ok=True)
    with serial.Serial(args.port, args.baud, timeout=1) as port, out.open("w", newline="") as file:
        writer = csv.DictWriter(file, fieldnames=COLUMNS)
        writer.writeheader()
        # Boards may reboot when serial port opens. Ignore initial startup noise.
        import time
        time.sleep(1.8)  # ESP32 may reboot when the USB serial port opens
        port.reset_input_buffer()
        port.write(b"DUMP\n")
        port.flush()
        started = time.monotonic()
        in_dump = False
        count = 0
        while True:
            raw = port.readline().decode("ascii", errors="replace").strip()
            if raw == "GG_DUMP_BEGIN":
                in_dump = True
                continue
            if raw == "GG_DUMP_END" and in_dump:
                break
            if not in_dump:
                if time.monotonic() - started > args.timeout:
                    raise TimeoutError("ESP32 did not respond to DUMP. Check serial port and LittleFS setup.")
                continue
            sample = parse_packet(raw)
            if sample:
                # received_utc reflects download time, NOT original measurement time.
                sample["received_utc"] = ""
                writer.writerow(sample)
                count += 1
    print(f"Downloaded {count} records -> {out}")
    if count == 0:
        print("No records found. Was LittleFS logging enabled and recording?")


if __name__ == "__main__":
    main()
