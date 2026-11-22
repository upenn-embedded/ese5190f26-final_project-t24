#!/usr/bin/env python3
"""Bench-only CSV capture from ESP32 USB serial. No body electrodes on non-isolated USB!"""
import argparse
import csv
from datetime import datetime, timezone
from pathlib import Path

COLUMNS = ["received_utc", "seq", "time_ms", "emg_adc", "force_N",
           "target_N", "force_valid", "on_target", "hold_complete"]


def parse_packet(line):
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
    return {"received_utc": datetime.now(timezone.utc).isoformat(timespec="milliseconds"),
            "seq": seq, "time_ms": time_ms, "emg_adc": emg,
            "force_N": round(force_dN / 10, 1) if valid else "",
            "target_N": round(target_dN / 10, 1), "force_valid": valid,
            "on_target": on, "hold_complete": done}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--port", required=True, help="ESP32 USB serial port, e.g. COM13")
    parser.add_argument("--out", required=True, help="Output CSV file")
    parser.add_argument("--baud", type=int, default=115200, help="ESP32 PC baud, NOT ATmega baud")
    args = parser.parse_args()
    try:
        import serial
    except ImportError as exc:
        raise SystemExit("Install pyserial: pip install pyserial") from exc

    out = Path(args.out)
    out.parent.mkdir(parents=True, exist_ok=True)
    existing = out.exists() and out.stat().st_size > 0
    with serial.Serial(args.port, args.baud, timeout=1) as port, out.open("a", newline="") as file:
        writer = csv.DictWriter(file, fieldnames=COLUMNS)
        if not existing:
            writer.writeheader()
        count = 0
        print(f"Capturing {args.port} -> {out}. Ctrl+C to stop. BENCH ONLY: no skin electrodes on USB.")
        try:
            while True:
                line = port.readline().decode("ascii", errors="replace")
                sample = parse_packet(line)
                if sample is not None:
                    writer.writerow(sample)
                    file.flush()
                    count += 1
                    if count % 50 == 0:
                        print(f"{count} records; last time_ms={sample['time_ms']}")
        except KeyboardInterrupt:
            print(f"Stopped; captured {count} valid records to {out}")


if __name__ == "__main__":
    main()
