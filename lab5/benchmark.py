"""Measure both views and row schedules and plot the speedup."""
import csv
import os
from pathlib import Path
import re
import subprocess

ROOT = Path(__file__).resolve().parent
os.environ.setdefault("MPLCONFIGDIR", str(ROOT / "build" / "matplotlib"))


def measure(view, schedule, threads):
    output = subprocess.check_output(
        [ROOT / "build" / "mandelbrot", "--view", str(view), "--schedule",
         schedule, "--threads", str(threads), "--no-images"],
        text=True,
    )
    serial, parallel = map(float, re.findall(r"\[([\d.]+)\] ms", output))
    workers = output.split("Worker times (ms):", 1)[1].strip()
    return view, schedule, threads, serial, parallel, round(serial / parallel, 3), workers


def main():
    subprocess.run(["make", "-C", ROOT], check=True)
    import matplotlib.pyplot as plt

    rows = []
    for view in (1, 2):
        for schedule in ("block", "cyclic"):
            for threads in range(2, 9):
                rows.append(measure(view, schedule, threads))
        rows.append(measure(view, "cyclic", 16))

    with (ROOT / "measurements.csv").open("w", newline="") as file:
        writer = csv.writer(file, lineterminator="\n")
        writer.writerow(("view", "schedule", "threads", "serial_ms", "parallel_ms",
                         "speedup", "worker_ms_by_id"))
        writer.writerows(rows)

    fig, axes = plt.subplots(1, 2, figsize=(10, 4), layout="constrained")
    for view, ax in enumerate(axes, 1):
        for schedule, label in (("block", "Блоки строк"), ("cyclic", "Чередование строк")):
            points = [row for row in rows if row[:2] == (view, schedule)]
            ax.plot([row[2] for row in points], [row[5] for row in points], "o-", label=label)
        ax.plot([2, 16], [2, 16], "--", color="gray", label="Линейное ускорение")
        ax.set(title=f"Вид {view}", xlabel="Потоки", ylabel="Ускорение, раз",
               xticks=[*range(2, 9), 16], ylim=(0, 17))
        ax.grid(alpha=0.25)
        ax.legend()
    fig.savefig(ROOT / "speedup.png", dpi=160)


if __name__ == "__main__":
    main()
