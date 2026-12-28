#!/usr/bin/env python3
"""Summarize private E3LAB /mqlog output. Run locally; do not publish character logs."""
import argparse
from collections import defaultdict
from pathlib import Path
import re

LINE = re.compile(r"\[E3LAB\]\s+optimized=(\S+)\s+character=(\S+)\s+class=(\S+)\s+elapsed=(\d+)s\s+loops=(\d+)\s+tribute=(\d+)\s+exchange=(\d+)", re.I)


def summarize(paths):
    groups = defaultdict(list)
    for path in paths:
        with path.open(encoding="utf-8", errors="replace") as stream:
            for line in stream:
                if match := LINE.search(line):
                    mode, character, cls, elapsed, loops, tribute, exchange = match.groups()
                    elapsed = int(elapsed)
                    if elapsed > 0:
                        groups[(character, cls, mode.upper())].append((elapsed, int(loops), int(tribute), int(exchange)))
    return groups


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("paths", nargs="+", type=Path, help="E3LAB log file(s) or directory containing logs")
    args = p.parse_args()
    paths = []
    for path in args.paths:
        if path.is_dir():
            paths.extend(p for p in path.rglob("*") if p.is_file() and p.suffix.lower() in (".log", ".txt"))
        else:
            paths.append(path)
    groups = summarize(sorted(set(paths)))
    if not groups:
        print("No matching E3LAB records with nonzero elapsed time found.")
        return 1
    print(f"{'Character':20} {'Class':5} {'Opt':7} {'Samples':>8} {'Seconds':>9} {'Loops/s':>9} {'Tribute/s':>10} {'Exchange/s':>11} {'Max gap':>8}")
    for (character, cls, mode), rows in sorted(groups.items()):
        total = sum(r[0] for r in rows)
        rates = [sum(r[i] for r in rows) / total for i in range(1, 4)]
        print(f"{character:20} {cls:5} {mode:7} {len(rows):8d} {total:9d} {rates[0]:9.1f} {rates[1]:10.1f} {rates[2]:11.1f} {max(r[0] for r in rows):8d}")
    print("Rates are time-weighted counts, not CPU usage. Max gap includes blocked main-loop time.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
