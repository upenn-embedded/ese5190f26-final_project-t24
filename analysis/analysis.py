"""GripGuru: rehabilitation-focused CSV + two plots (no summary.md).

Run from the project root:
    python analysis/analyze.py --input analysis/data/session01.csv --out analysis/results/session01

Add --emg-valid ONLY if electrodes were properly connected throughout every analyzed
recording segment (no plugging/unplugging during the recording). Otherwise EMG numbers
are left blank in the CSV, although the raw EMG chart is still provided for debugging.
"""
import argparse
import csv
import math
from pathlib import Path
from statistics import mean

import matplotlib.pyplot as plt

# A brief pass through the target range is not a sustained grip attempt.
MIN_HOLD_S = 0.5
TARGET_TOLERANCE_N = 5.0
MAX_SAMPLE_GAP_MS = 500

COLUMNS = [
    "session", "start_s", "target_N", "hold_s", "avg_force_N",
    "avg_force_error_N", "avg_emg_adc", "passed_5s",
]


def read_csv(path):
    with path.open(newline="", encoding="utf-8-sig") as file:
        reader = csv.DictReader(file)
        header = reader.fieldnames or []
        required = ("time_ms", "emg_adc", "force_N", "target_N")
        if not all(name in header for name in required):
            raise ValueError("CSV needs columns: " + ", ".join(required))
        records = []
        for line_no, item in enumerate(reader, start=2):
            try:
                t = int(item["time_ms"])
                emg = float(item["emg_adc"])
                force = float(item["force_N"])
                target = float(item["target_N"])
                valid = (item.get("force_valid", "1") == "1")
                if not all(map(math.isfinite, (emg, force, target))):
                    raise ValueError("non-finite sensor reading")
                records.append((t, emg, force, target, valid and force >= 0))
            except (TypeError, ValueError) as error:
                raise ValueError(f"Invalid CSV row {line_no}: {error}") from error
    if not records:
        raise ValueError("No data in CSV")
    return records


def split_sessions(records):
    sessions = []
    current = []
    for record in records:
        if current and record[0] <= current[-1][0]:
            sessions.append(current)
            current = []
        current.append(record)
    if current:
        sessions.append(current)
    return sessions


def get_episodes(records):
    episodes = []
    current = []
    for record in records:
        t, _, force, target, valid = record
        in_range = valid and target > 0 and abs(force - target) <= TARGET_TOLERANCE_N
        uninterrupted = (not current or
                         (t - current[-1][0] <= MAX_SAMPLE_GAP_MS and
                          target == current[-1][3]))
        if not in_range or not uninterrupted:
            if current:
                episodes.append(current)
            current = []
        if in_range:
            current.append(record)
    if current:
        episodes.append(current)
    return episodes


def write_rehab_csv(sessions, output_path, emg_valid):
    count = 0
    with output_path.open("w", newline="", encoding="utf-8") as file:
        writer = csv.DictWriter(file, fieldnames=COLUMNS)
        writer.writeheader()
        for session_id, records in enumerate(sessions, start=1):
            for episode in get_episodes(records):
                duration_s = (episode[-1][0] - episode[0][0]) / 1000
                if duration_s < MIN_HOLD_S:
                    continue
                target = episode[0][3]
                writer.writerow({
                    "session": session_id,
                    "start_s": f"{episode[0][0] / 1000:.2f}",
                    "target_N": f"{target:.1f}",
                    "hold_s": f"{duration_s:.2f}",
                    "avg_force_N": f"{mean(r[2] for r in episode):.2f}",
                    "avg_force_error_N": f"{mean(abs(r[2] - target) for r in episode):.2f}",
                    "avg_emg_adc": f"{mean(r[1] for r in episode):.0f}" if emg_valid else "",
                    "passed_5s": "Yes" if duration_s >= 5 else "No",
                })
                count += 1
    return count


def make_plots(records, directory):
    times = [(r[0] - records[0][0]) / 1000 for r in records]
    fig, ax = plt.subplots(figsize=(9, 4))
    ax.plot(times, [r[1] for r in records])
    ax.set(title="GripGuru: EMG over time (ADC counts)", xlabel="Time (s)",
           ylabel="MyoWare ENV (ADC counts)")
    ax.grid(alpha=0.25)
    fig.tight_layout()
    fig.savefig(directory / "emg_vs_time.png", dpi=150)
    plt.close(fig)

    force = [r[2] if r[4] else math.nan for r in records]
    target = [r[3] for r in records]
    fig, ax = plt.subplots(figsize=(9, 4))
    ax.plot(times, force, label="Force")
    ax.plot(times, target, "--", label="Target")
    ax.fill_between(times, [v - 5 for v in target], [v + 5 for v in target],
                    alpha=0.13, label="Target ±5 N")
    ax.set(title="GripGuru: Grip force vs target", xlabel="Time (s)",
           ylabel="Force (N)")
    ax.grid(alpha=0.25)
    ax.legend()
    fig.tight_layout()
    fig.savefig(directory / "force_vs_target.png", dpi=150)
    plt.close(fig)


def main():
    parser = argparse.ArgumentParser(description="GripGuru: simple rehabilitation metrics to CSV")
    parser.add_argument("--input", type=Path, required=True)
    parser.add_argument("--out", type=Path, required=True)
    parser.add_argument("--emg-valid", action="store_true", help="Only if electrodes stayed properly connected for ALL recorded sessions")
    args = parser.parse_args()
    args.out.mkdir(parents=True, exist_ok=True)
    sessions = split_sessions(read_csv(args.input))
    count = write_rehab_csv(sessions, args.out / "rehab_analysis.csv", args.emg_valid)
    # Charts show only the longest continuous session; each session still appears in CSV.
    make_plots(max(sessions, key=len), args.out)
    # Remove obsolete outputs left by previous versions in the same output folder.
    for old in ("summary.md", "summary.json"):
        (args.out / old).unlink(missing_ok=True)
    print(f"Saved: {args.out / 'rehab_analysis.csv'} ({count} target-hold attempts)")
    print("Saved: emg_vs_time.png, force_vs_target.png")
    if len(sessions) > 1:
        print(f"Note: {len(sessions)} timestamp sessions detected; CSV includes all, plots show the longest one.")
    if not args.emg_valid:
        print("EMG mean is blank: electrode connection was not verified for the full session.")


if __name__ == "__main__":
    main()
