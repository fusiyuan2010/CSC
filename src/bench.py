#!/usr/bin/env python3
"""Measure CSArc round trips, including disk I/O. Every run checks the output."""

import argparse
import os
import statistics
import subprocess
import sys
import tempfile
import time
from pathlib import Path


def timed(*cmd):
    start = time.perf_counter()
    with subprocess.Popen(cmd, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL) as job:
        _, status, usage = os.wait4(job.pid, 0)
        job.returncode = os.waitstatus_to_exitcode(status)
        elapsed = time.perf_counter() - start
        if job.returncode:
            raise subprocess.CalledProcessError(job.returncode, cmd)
    mib = 1024**2 if sys.platform == "darwin" else 1024
    return elapsed, usage.ru_maxrss / mib


def benchmark(binary, level, source, tmp):
    archive = tmp / "bench.csa"
    output = tmp / "out"
    enc, enc_mem = timed(binary, "a", "-f", "-t1", f"-m{level}", "-d32m", archive, source.name)
    dec, dec_mem = timed(binary, "x", "-t1", "-o", output, archive)
    extracted = output / source.name
    subprocess.run(["cmp", source, extracted], check=True)
    extracted.unlink()
    return archive.stat().st_size, enc, dec, enc + dec, enc_mem, dec_mem


def report(label, name, level, row):
    size, enc, dec, total, peak_enc, peak_dec = row
    print(
        f"{label} {name} -m{level}  {size:,.0f} bytes  "
        f"{enc:.3f}s + {dec:.3f}s  total {total:.3f}s  "
        f"peak RSS {peak_enc:.1f}/{peak_dec:.1f} MiB",
        flush=True,
    )


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("input", type=Path)
    parser.add_argument("--baseline", type=Path)
    parser.add_argument("--runs", type=int, default=3)
    parser.add_argument("--levels", type=int, nargs="+", default=[2, 5])
    args = parser.parse_args()
    if args.runs < 1 or any(level not in range(1, 6) for level in args.levels):
        parser.error("Use a positive run count and levels 1 through 5")
    source = args.input.resolve(strict=True)
    current = Path(__file__).resolve().with_name("csarc")
    binaries = {"current": current}
    if args.baseline:
        binaries = {"baseline": args.baseline.resolve(strict=True), **binaries}
    os.chdir(source.parent)
    with tempfile.TemporaryDirectory() as tmp:
        for level in args.levels:
            results = {name: [] for name in binaries}
            for i in range(args.runs):
                for name in binaries if i % 2 == 0 else reversed(binaries):
                    row = benchmark(binaries[name], level, source, Path(tmp))
                    results[name].append(row)
                    report(i + 1, name, level, row)
            for name, rows in results.items():
                report("median", name, level, map(statistics.median, zip(*rows)))


if __name__ == "__main__":
    main()
