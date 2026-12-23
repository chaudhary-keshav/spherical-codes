"""Try to beat entries of the public list of best known spherical codes, https://spherical-codes.org

    python3 run.py 6,200 7,260                 try these entries: dimension,points
    python3 run.py --random 80 --seed 1        try entries drawn at random (see --dimensions and --points)
    python3 run.py --check                     only check the codes in codes/ against the list as it is now

For every entry: download the best known code, search, refine, check exactly (check.py) and compare. Better codes go to
codes/. Needs a C++ compiler and curl. This program uploads nothing.
"""
import argparse
import pathlib
import random
import subprocess
import time
from concurrent.futures import ThreadPoolExecutor

import check

HERE = pathlib.Path(__file__).parent
SITE, DATA, BEST, SEARCH = "https://spherical-codes.org", HERE / "data", HERE / "codes", HERE / "data" / "search"


def get(path):
    return subprocess.run(["curl", "-sfL", "-m", "60", f"{SITE}/{path}"], capture_output=True, text=True, check=True).stdout


def the_list():
    """{(dimension, points): cosine * 10^12}. An entry that is not listed has the value of the next larger code."""
    best = {}
    for line in get("plain").splitlines():
        d, n, c = line.split(",")[:3]
        whole, _, digits = c.partition(".")
        best[int(d), int(n)] = int(whole or 0) * 10**12 + int(digits.ljust(12, "0"))
    return best


def listed(best, d, n):
    return min(c for (a, b), c in best.items() if a == d and b >= n)


def attempt(d, n, best, seconds):
    old, found, new = (DATA / f"{d}_{n}.{x}.txt" for x in ("list", "found", "new"))
    if not old.exists():
        old.write_text(get(f"coordinates/{d}/{n}"))
        time.sleep(0.2)
    record = listed(best, d, n)
    found.unlink(missing_ok=True)
    subprocess.run([SEARCH, "find", str(d), str(n), old, found, str(seconds)], stdout=subprocess.DEVNULL)
    if not found.exists():
        return d, n, record, None
    subprocess.run([SEARCH, "refine", str(d), str(n), found, new, f"{record / 1e12:.12f}"], stdout=subprocess.DEVNULL)
    value = check.largest_cosine(check.points(new, d))[0]
    kept = BEST / f"{d}_{n}.txt"
    if value < record and (not kept.exists() or value < check.largest_cosine(check.points(kept, d))[0]):
        kept.write_text(new.read_text())
    return d, n, record, value


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("entries", nargs="*")
    p.add_argument("--random", type=int, default=0)
    p.add_argument("--seed", type=int, default=1)
    p.add_argument("--dimensions", type=int, nargs=2, default=(4, 10))
    p.add_argument("--points", type=int, nargs=2, default=(100, 400))
    p.add_argument("--seconds", type=int, default=30, help="search time for each entry; refining comes on top, usually less than a minute")
    p.add_argument("--jobs", type=int, default=8)
    p.add_argument("--check", action="store_true")
    a = p.parse_args()
    DATA.mkdir(exist_ok=True), BEST.mkdir(exist_ok=True)
    best = the_list()
    if a.check:
        for f in sorted(BEST.glob("*.txt"), key=lambda f: [int(x) for x in f.stem.split("_")]):
            d, n = map(int, f.stem.split("_"))
            points = check.points(f, d)
            value, record = check.largest_cosine(points)[0], listed(best, d, n)
            assert len(points) == n
            print(f"{n:4} points in {d:2} dimensions: list {record / 1e12:.12f}, ours {value / 1e12:.12f}",
                  "BETTER" if value < record else "IS THE RECORD" if value == record else "beaten by someone")
        return
    subprocess.run(["c++", "-std=c++17", "-O3", "-ffast-math", "-mcpu=native", HERE / "search.cpp", "-o", SEARCH], check=True)
    entries = [tuple(map(int, x.split(","))) for x in a.entries]
    if a.random:
        random.seed(a.seed)
        (d1, d2), (n1, n2) = a.dimensions, a.points
        entries += random.sample([x for x in best if d1 <= x[0] <= d2 and n1 <= x[1] <= n2], a.random)
    better = 0
    with ThreadPoolExecutor(a.jobs) as pool:
        for d, n, record, value in pool.map(lambda x: attempt(*x, best, a.seconds), entries):
            if value is not None and value < record:
                better += 1
                print(f"BETTER {n} points in {d} dimensions: {record / 1e12:.12f} -> {value / 1e12:.12f}", flush=True)
    print(f"{better} of {len(entries)} entries are better than the list")


if __name__ == "__main__":
    main()
