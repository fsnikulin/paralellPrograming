#!/usr/bin/env python3
"""Измерить MPI-умножение и проверить итоговые матрицы."""

import argparse
import csv
import filecmp
from pathlib import Path
import random
from statistics import median
import subprocess
import sys
import tempfile

LAB = Path(__file__).resolve().parents[1]
LAB1 = LAB.parent / "lab1"


def matrix_input(n, name, seed, workspace, verify_with_seq):
    existing = LAB1 / "data" / f"{name}_{n}.txt"
    if existing.is_file():
        return existing
    path = workspace / existing.name
    if verify_with_seq:
        rng = random.Random(seed)
        with path.open("w") as stream:
            stream.write(f"{n}\n")
            for _ in range(n):
                stream.write(" ".join(str(rng.randint(-10, 10)) for _ in range(n)) + "\n")
        return path
    subprocess.run(
        [sys.executable, LAB1 / "scripts/generate.py", str(n), path, "--seed", str(seed)],
        check=True,
    )
    return path


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--launcher", default="mpiexec")
    parser.add_argument("--launcher-arg", action="append", default=[])
    parser.add_argument("--sizes", nargs="+", type=int, default=[200, 400, 800, 1200, 1600, 2000])
    parser.add_argument("--processes", nargs="+", type=int, default=[1, 2, 4, 8])
    parser.add_argument("--repeats", type=int, default=3)
    parser.add_argument("--output", type=Path, default=LAB / "results")
    parser.add_argument("--verify-with-seq", action="store_true",
                        help="сверить MPI с последовательной версией без NumPy")
    args = parser.parse_args()
    if min(*args.sizes, *args.processes, args.repeats) < 1:
        parser.error("размеры, число процессов и повторов должны быть положительными")

    if not args.verify_with_seq:
        import numpy as np
        sys.path.insert(0, str(LAB1 / "scripts"))
        from verify import load

    runs = []
    summary = []
    with tempfile.TemporaryDirectory() as directory:
        workspace = Path(directory)
        result = workspace / "C.txt"
        sequential_result = workspace / "C-seq.txt"
        for n in args.sizes:
            a = matrix_input(n, "A", n, workspace, args.verify_with_seq)
            b = matrix_input(n, "B", n + 1, workspace, args.verify_with_seq)
            if not args.verify_with_seq:
                reference = load(a) @ load(b)
            for mode, processes in [("seq", 1), *(("mpi", p) for p in args.processes)]:
                output_path = sequential_result if args.verify_with_seq and mode == "seq" else result
                output = subprocess.check_output(
                    [args.launcher, *args.launcher_arg, "-n", str(processes), LAB / "build/matmul",
                     a, b, output_path, mode, str(args.repeats)],
                    universal_newlines=True,
                )
                if args.verify_with_seq:
                    verified = mode == "seq" or filecmp.cmp(result, sequential_result, shallow=False)
                    filecmp.clear_cache()
                    error = 0.0
                else:
                    actual = load(result)
                    verified = np.allclose(actual, reference, rtol=1e-9, atol=1e-9)
                    error = float(np.max(np.abs(actual - reference)))
                if not verified:
                    raise RuntimeError(f"N={n}, {mode}, процессов={processes}: ошибка проверки")
                rows = list(csv.DictReader(output.splitlines()))
                if len(rows) != args.repeats or any(
                    (row["method"], int(row["n"]), int(row["processes"]), int(row["run"]))
                    != (mode, n, processes, repeat)
                    for repeat, row in enumerate(rows, start=1)
                ):
                    raise RuntimeError(f"N={n}, {mode}, процессов={processes}: неполная серия")
                runs.extend(dict(row, max_abs_error=error) for row in rows)
                times = [float(row["time_s"]) for row in rows]
                seconds = median(times)
                if mode == "seq":
                    baseline = seconds
                speedup = baseline / seconds
                summary.append({
                    "method": mode, "n": n, "processes": processes, "samples": len(times),
                    "median_s": seconds, "min_s": min(times), "max_s": max(times),
                    "speedup": speedup, "efficiency": speedup / processes,
                    "gflops": 2 * n**3 / seconds / 1e9, "max_abs_error": error,
                })
            print(f"N={n}: проверены последовательный режим и MPI {args.processes}", flush=True)

    args.output.mkdir(parents=True, exist_ok=True)
    for name, rows in [("runs.csv", runs), ("summary.csv", summary)]:
        with (args.output / name).open("w", newline="") as stream:
            writer = csv.DictWriter(stream, fieldnames=rows[0], lineterminator="\n")
            writer.writeheader()
            writer.writerows(rows)


if __name__ == "__main__":
    main()
