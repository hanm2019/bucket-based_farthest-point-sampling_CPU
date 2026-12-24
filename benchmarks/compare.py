"""Compare two Linux Release builds using the programs' CPU timers."""

import argparse
import random
import re
import subprocess
import tempfile
from pathlib import Path
from statistics import median


def cases(folder):
    cloud = Path(__file__).resolve().parents[1] / "data" / "000000.txt"
    for count, heights in [(4096, range(5, 10)), (16384, [6, 7])]:
        for height in heights:
            yield cloud, ["kdline", str(height)], count
        yield cloud, ["kdtree"], count

    uniform = folder / "uniform.txt"
    rng = random.Random(42)
    with uniform.open("w") as file:
        for _ in range(49497):
            print(rng.random(), rng.random(), rng.random(), file=file)
    yield uniform, ["kdline", "7"], 4096

    grid = folder / "grid.txt"
    with grid.open("w") as file:
        for i in range(64 * 64 * 12):
            print(i % 64, i // 64 % 64, i // 4096, file=file)
    yield grid, ["kdline", "7"], 4096
    for count in [4096, 16384]:
        yield cloud, ["baseline"], count


def measure(build, data, command, count):
    program, *args = command
    output = subprocess.check_output(
        [build / program, *args, str(count), data], text=True
    )
    times = {name: float(value) for name, value in
             re.findall(r"(RunTime|Build)\s*:(\S+)us", output)}
    total = times["RunTime"] / 1000
    build_time = times.get("Build", 0) / 1000
    return total, build_time, total - build_time


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("before", type=Path)
    parser.add_argument("after", type=Path)
    parser.add_argument("--repeats", type=int, default=20)
    args = parser.parse_args()
    if args.repeats < 1:
        parser.error("--repeats must be positive")
    builds = [args.before, args.after]
    print("input,program,count,stage,before_ms,after_ms,change_percent")
    with tempfile.TemporaryDirectory() as folder:
        for data, command, count in cases(Path(folder)):
            runs = [[], []]
            for i in range(-2, args.repeats):
                for version in ([1, 0] if i % 2 else [0, 1]):
                    times = measure(builds[version], data, command, count)
                    if i >= 0:
                        runs[version].append(times)
            for k, stage in enumerate(["total", "build", "sampling"]):
                old, new = [median(row[k] for row in run) for run in runs]
                if old:
                    change = 100 * (new / old - 1)
                    print(f"{data.stem},{' '.join(command)},{count},{stage},"
                          f"{old:.3f},{new:.3f},{change:+.2f}", flush=True)


if __name__ == "__main__":
    main()
