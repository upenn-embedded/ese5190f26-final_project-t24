#!/usr/bin/env python3
"""GripGuru EMG + force analysis for aligned 100-ms CSV records.

- Does not invent measurements or use synthetic data unless the user provides it.
- An 'achieved' five-second hold is verified from logged, timestamped samples.
- EMG ADC average is MyoWare ENV, not raw surface EMG or EMG RMS.
- The EMG/force ratio is an exploratory device-level measure (ADC counts/N).
"""
import argparse
import csv
import json
import math
import statistics as stats
from pathlib import Path

HOLD_MS = 5000
TOL_N = 5.0
MAX_GAP_MS = 500
BASELINE_MAX_FORCE_N = 2.0


def _number(value):
    try:
        return float(value)
    except (TypeError, ValueError):
        return math.nan


def load_data(path):
    samples = []
    with open(path, newline="", encoding="utf-8-sig") as f:
        reader = csv.DictReader(f)
        required = {"time_ms", "emg_adc", "force_N", "target_N", "force_valid"}
        if not required.issubset(reader.fieldnames or []):
            raise ValueError(f"Missing CSV columns: {sorted(required - set(reader.fieldnames or []))}")
        for row_number, r in enumerate(reader, 2):
            t = int(r["time_ms"])
            valid = int(r["force_valid"]) == 1
            emg = int(r["emg_adc"])
            force = _number(r["force_N"]) if valid else math.nan
            target = float(r["target_N"])
            if not 0 <= emg <= 1023 or not 0 <= target <= 100 or not (0 <= t <= 0xFFFFFFFF):
                raise ValueError(f"Invalid data at CSV row {row_number}")
            if valid and (not math.isfinite(force) or force < 0):
                raise ValueError(f"Invalid force at CSV row {row_number}")
            if samples and t <= samples[-1]["time_ms"]:
                raise ValueError(f"Non-increasing MCU time at CSV row {row_number}; separate sessions before analysis")
            inside = bool(valid and target > 0 and abs(force - target) <= TOL_N + 1e-9)
            flag = r.get("on_target", "")
            mismatch = bool(str(flag).strip() not in ("", str(int(inside))))
            samples.append({"time_ms": t, "emg_adc": emg,
                            "force_N": force, "target_N": target,
                            "valid": valid, "on_target": inside,
                            "firmware_on_target_mismatch": mismatch,
                            "hold_complete": str(r.get("hold_complete", "0")).strip() == "1"})
    if not samples:
        raise ValueError("No data rows in CSV")
    return samples


def detect_episodes(samples, baseline_adc=None):
    """Consecutive, valid on-target rows; no interpolation across invalids or gaps."""
    groups = []
    active = []
    for s in samples:
        contiguous = bool(active and s["on_target"] and
                          s["target_N"] == active[-1]["target_N"] and
                          0 < s["time_ms"] - active[-1]["time_ms"] <= MAX_GAP_MS)
        if active and not contiguous:
            groups.append(active)
            active = []
        if s["on_target"]:
            active.append(s)
    if active:
        groups.append(active)

    result = []
    for group in groups:
        duration = group[-1]["time_ms"] - group[0]["time_ms"]
        mean_force = stats.mean(s["force_N"] for s in group)
        mean_emg = stats.mean(s["emg_adc"] for s in group)
        emg_corr = (stats.mean(max(0.0, s["emg_adc"] - baseline_adc) for s in group)
                    if baseline_adc is not None else None)
        result.append({
            "start_ms": group[0]["time_ms"],
            "end_ms": group[-1]["time_ms"],
            "duration_s": round(duration / 1000.0, 3),
            "target_N": group[0]["target_N"],
            "samples": len(group),
            "five_second_hold_from_samples": duration >= HOLD_MS,
            "firmware_reported_complete": any(s["hold_complete"] for s in group),
            "mean_force_N": round(mean_force, 3),
            "force_std_N": round(stats.pstdev(s["force_N"] for s in group), 3),
            "force_rmse_from_target_N": round(math.sqrt(stats.mean(
                (s["force_N"] - s["target_N"]) ** 2 for s in group)), 3),
            "mean_emg_adc": round(mean_emg, 3),
            "mean_emg_above_baseline_adc": round(emg_corr, 3) if emg_corr is not None else None,
            "emg_to_force_adc_per_N": round(emg_corr / mean_force, 5)
            if emg_corr is not None and mean_force > 0 else None,
            "raw_emg_to_force_adc_per_N": round(mean_emg / mean_force, 5) if mean_force > 0 else None,
        })
    return result


def summarize(samples):
    rest = [s["emg_adc"] for s in samples if s["valid"] and
            s["force_N"] <= BASELINE_MAX_FORCE_N]
    baseline = float(stats.median(rest)) if rest else None
    episodes = detect_episodes(samples, baseline)
    eligible = [s for s in samples if s["valid"] and s["target_N"] > 0]
    successful = [x for x in episodes if x["five_second_hold_from_samples"]]
    result = {
        "record_count": len(samples),
        "session_duration_s": round((samples[-1]["time_ms"] - samples[0]["time_ms"]) / 1000.0, 3),
        "invalid_force_record_count": sum(not s["valid"] for s in samples),
        "firmware_on_target_mismatch_count": sum(s["firmware_on_target_mismatch"] for s in samples),
        "median_sampling_interval_ms": stats.median(
            b["time_ms"] - a["time_ms"] for a, b in zip(samples, samples[1:]))
            if len(samples) > 1 else None,
        "eligible_on_target_records": len(eligible),
        "on_target_fraction": round(sum(s["on_target"] for s in eligible) / len(eligible), 4)
            if eligible else None,
        "rest_sample_count": len(rest),
        "rest_emg_baseline_adc": baseline,
        "five_second_holds_in_recording": len(successful),
        "five_second_hold_intervals": episodes,
        "notes": [
            "ADC data are 50-sample averages of MyoWare ENV; not raw EMG or RMS.",
            "Force comparisons use nominal Newton calibration; sensor accuracy must be validated separately.",
            "EMG/Force is an exploratory baseline-corrected ADC-count/N metric, not a clinical diagnosis.",
            "5-second holds are inferred from ~100-ms samples and cannot exclude brief excursions between samples.",
            "Intervals >500 ms or invalid records break an on-target episode.",
        ],
    }
    return result


def write_outputs(samples, summary, directory):
    directory = Path(directory)
    directory.mkdir(parents=True, exist_ok=True)
    (directory / "summary.json").write_text(json.dumps(summary, indent=2), encoding="utf-8")
    episodes = summary["five_second_hold_intervals"]
    with (directory / "hold_episodes.csv").open("w", newline="", encoding="utf-8") as file:
        fields = ["start_ms", "end_ms", "duration_s", "target_N", "samples",
                  "five_second_hold_from_samples", "firmware_reported_complete",
                  "mean_force_N", "force_std_N", "force_rmse_from_target_N",
                  "mean_emg_adc", "mean_emg_above_baseline_adc",
                  "emg_to_force_adc_per_N", "raw_emg_to_force_adc_per_N"]
        writer = csv.DictWriter(file, fieldnames=fields)
        writer.writeheader()
        writer.writerows(episodes)

    fraction = summary["on_target_fraction"]
    lines = ["# GripGuru EMG + Force Analysis", "",
             "## Session", "",
             f"- Records: **{summary['record_count']}**",
             f"- Duration: **{summary['session_duration_s']} s**",
             f"- Median received sample interval: **{summary['median_sampling_interval_ms']} ms**",
             f"- Invalid force records: **{summary['invalid_force_record_count']}**",
             f"- On-target fraction (valid records with target > 0): **{f'{100*fraction:.1f}%' if fraction is not None else 'N/A'}**",
             f"- Rest EMG baseline: **{summary['rest_emg_baseline_adc'] if summary['rest_sample_count'] else 'Unavailable'} ADC counts** (n={summary['rest_sample_count']})",
             f"- Sample-verified 5-second holds: **{summary['five_second_holds_in_recording']}**",
             "", "## 5-second hold episodes", "",
             "| Start (s) | Duration (s) | Target (N) | Mean Force (N) | Mean EMG (ADC) | Corrected EMG/Force (ADC/N) | Qualified |",
             "|---:|---:|---:|---:|---:|---:|:---:|" ]
    for e in episodes:
        ratio = (str(e["emg_to_force_adc_per_N"]) if e["emg_to_force_adc_per_N"] is not None
                 else "N/A")
        lines.append(f"| {e['start_ms']/1000:.2f} | {e['duration_s']:.2f} | {e['target_N']:.1f} | "
                     f"{e['mean_force_N']:.2f} | {e['mean_emg_adc']:.2f} | {ratio} | "
                     f"{'Yes' if e['five_second_hold_from_samples'] else 'No'} |")
    if not episodes:
        lines.append("| — | — | — | — | — | — | — |")
    lines.extend(["", "## Interpretation limits", ""] + ["- " + n for n in summary["notes"]])
    (directory / "summary.md").write_text("\n".join(lines) + "\n", encoding="utf-8")

    import matplotlib
    matplotlib.use("Agg")
    import matplotlib.pyplot as plt
    xs = [s["time_ms"] / 1000 for s in samples]
    force = [s["force_N"] if s["valid"] else float("nan") for s in samples]
    targets = [s["target_N"] if s["target_N"] > 0 else float("nan") for s in samples]

    fig, ax = plt.subplots(figsize=(11, 4))
    ax.plot(xs, force, linewidth=1.5, label="Measured force (N)")
    ax.plot(xs, targets, linestyle="--", linewidth=1, label="Target (N)")
    ax.fill_between(xs, [t - TOL_N for t in targets], [t + TOL_N for t in targets],
                    alpha=.15, label="Target ±5 N")
    for ep in episodes:
        if ep["five_second_hold_from_samples"]:
            ax.axvspan(ep["start_ms"]/1000, ep["end_ms"]/1000, alpha=.12)
    ax.set(xlabel="ATmega time (s)", ylabel="Force (N)", title="GripGuru | Force vs Target")
    ax.legend(loc="best")
    ax.grid(alpha=.2)
    fig.tight_layout()
    fig.savefig(directory / "force_vs_target.png", dpi=160)
    plt.close(fig)

    fig, ax = plt.subplots(figsize=(11, 4))
    ax.plot(xs, [s["emg_adc"] for s in samples], linewidth=1.3,
            label="EMG ENV 50-sample average (ADC counts)")
    if summary["rest_emg_baseline_adc"] is not None:
        ax.axhline(summary["rest_emg_baseline_adc"], linestyle="--", linewidth=1,
                   label="Rest baseline")
    for ep in episodes:
        if ep["five_second_hold_from_samples"]:
            ax.axvspan(ep["start_ms"]/1000, ep["end_ms"]/1000, alpha=.12)
    ax.set(xlabel="ATmega time (s)", ylabel="EMG (0–1023 ADC counts)",
           title="GripGuru | EMG Envelope vs Time")
    ax.legend(loc="best")
    ax.grid(alpha=.2)
    fig.tight_layout()
    fig.savefig(directory / "emg_vs_time.png", dpi=160)
    plt.close(fig)


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--input", required=True, help="Aligned GripGuru CSV capture")
    p.add_argument("--out", default="results", help="Output directory")
    args = p.parse_args()
    data = load_data(args.input)
    results = summarize(data)
    write_outputs(data, results, args.out)
    print(f"Wrote analysis to {args.out}")
    print(f"Rows: {results['record_count']}; verified >=5s holds: {results['five_second_holds_in_recording']}; "
          f"baseline: {results['rest_emg_baseline_adc']} ADC counts")


if __name__ == "__main__":
    main()
