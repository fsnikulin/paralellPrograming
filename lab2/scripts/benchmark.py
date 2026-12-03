#!/usr/bin/env python3
"""Измерить OpenMP на масках из разных физических ядер Linux."""

import argparse
import csv
import os
from pathlib import Path
import subprocess
import sys
import tempfile

import numpy as np


LAB = Path(__file__).resolve().parents[1]
LAB1 = LAB.parent / "lab1"
sys.path.insert(0, str(LAB1 / "scripts"))
from verify import load


def physical_cpus():
    cores = {}
    for cpu in sorted(os.sched_getaffinity(0)):
        topology = Path(f"/sys/devices/system/cpu/cpu{cpu}/topology")
        package = (topology / "physical_package_id").read_text().strip()
        core = (topology / "core_id").read_text().strip()
        cores.setdefault((package, core), cpu)
    return list(cores.values())


def matrix_input(n, name, seed, workspace):
    existing = LAB1 / "data" / f"{name}_{n}.txt"
    if existing.is_file():
        return existing
    path = workspace / existing.name
    subprocess.run(
        [sys.executable, LAB1 / "scripts/generate.py", str(n), path, "--seed", str(seed)],
        check=True,
    )
    return path


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--sizes", nargs="+", type=int, default=[200, 400, 800, 1200, 1600, 2000])
    parser.add_argument("--cores", nargs="+", type=int, default=[1, 2, 4, 8])
    parser.add_argument("--threads", nargs="+", type=int, default=[1, 2, 4, 8])
    parser.add_argument("--repeats", type=int, default=3)
    parser.add_argument("--output", type=Path, default=LAB / "results" / "runs.csv")
    parser.add_argument("--resume", type=Path, help="CSV с завершёнными конфигурациями")
    args = parser.parse_args()
    cpus = physical_cpus()
    if min(*args.sizes, *args.cores, *args.threads, args.repeats) < 1:
        parser.error("размеры, число ядер, потоков и повторов должны быть положительными")
    if max(args.cores) > len(cpus):
        parser.error(f"доступно физических ядер: {len(cpus)}. Укажите подходящие --cores")

    env = os.environ.copy()
    env.update(OMP_PROC_BIND="false", OMP_WAIT_POLICY="PASSIVE", OMP_THREAD_LIMIT=str(max(args.threads)))
    columns = [
        "method", "n", "cores", "cpus", "threads", "actual_threads", "run",
        "time_s", "gflops", "max_abs_error",
    ]

    completed = {}
    if args.resume:
        with args.resume.open(newline="") as stream:
            for row in csv.DictReader(stream):
                key = (int(row["n"]), int(row["cores"]), row["method"], int(row["threads"]))
                completed.setdefault(key, []).append(row)

    args.output.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory() as directory:
        workspace = Path(directory)
        result = workspace / "C.txt"
        with tempfile.NamedTemporaryFile(
            mode="w", newline="", dir=args.output.parent, prefix=".runs-", delete=False
        ) as raw:
            staged = Path(raw.name)
            try:
                writer = csv.DictWriter(raw, fieldnames=columns, lineterminator="\n")
                writer.writeheader()
                for n in args.sizes:
                    a = matrix_input(n, "A", n, workspace)
                    b = matrix_input(n, "B", n + 1, workspace)
                    reference = None
                    configs = [(1, "seq")]
                    configs.extend((cores, str(t)) for cores in args.cores for t in args.threads)
                    for cores, mode in configs:
                        mask = ",".join(map(str, cpus[:cores]))
                        method = "seq" if mode == "seq" else "omp"
                        threads = 1 if method == "seq" else int(mode)
                        cached = completed.get((n, cores, method, threads), [])
                        if [int(row["run"]) for row in cached] == list(range(1, args.repeats + 1)) and all(
                            row["cpus"] == mask and int(row["actual_threads"]) == threads for row in cached
                        ):
                            writer.writerows(cached)
                            raw.flush()
                            continue
                        if reference is None:
                            reference = load(a) @ load(b)
                        output = subprocess.check_output(
                            ["taskset", "-c", mask, LAB / "build/matmul",
                             a, b, result, mode, str(args.repeats)],
                            env=env, text=True,
                        )
                        actual = load(result)
                        error = float(np.max(np.abs(actual - reference)))
                        if not np.allclose(actual, reference, rtol=1e-9, atol=1e-9):
                            raise RuntimeError(f"N={n}, cores={cores}, mode={mode}: ошибка {error}")
                        rows = list(csv.DictReader(output.splitlines()))
                        if len(rows) != args.repeats or any(
                            row["threads"] != row["actual_threads"] for row in rows
                        ):
                            raise RuntimeError(f"неполная серия: N={n}, cores={cores}, mode={mode}")
                        for row in rows:
                            writer.writerow(dict(row, cores=cores, cpus=mask, max_abs_error=error))
                        raw.flush()
                    print(f"N={n}: проверены все {len(configs)} конфигураций", flush=True)
                raw.close()
                staged.replace(args.output)
            finally:
                staged.unlink(missing_ok=True)


if __name__ == "__main__":
    main()
