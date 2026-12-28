#!/usr/bin/env python3
"""Read-only include/subroutine/event inventory for the RoF2 macro distribution.
Does not execute MQ2 code or inspect runtime character INIs.
"""
from __future__ import annotations

import argparse
import collections
import re
import sys
from pathlib import Path

INCLUDE = re.compile(r"^\s*#include\s+(.+?)\s*$", re.I)
SUB = re.compile(r"^\s*sub\s+([\w]+)\b", re.I)
EVENT = re.compile(r"^\s*#event\s+(\w+)\b", re.I)
DISPATCH = re.compile(r"^\s*/doevents\s+(\w+)\b", re.I)
PAIR = ("Alerts", "Assists", "Basics", "BegForBuffs", "BuffCheck", "Casting", "Heals", "Loot", "Pets", "Utilities", "Wait4Rez")


def read_lines(path: Path) -> list[str]:
    return path.read_text(encoding="utf-8-sig", errors="replace").splitlines()


def audit(root: Path, entry: str) -> int:
    # Legacy MQ treats includes as relative to the Macros directory.
    # Resolve case-insensitively to match Windows semantics.
    paths = {p.relative_to(root).as_posix().casefold(): p for p in root.rglob("*") if p.is_file()}
    visited: set[str] = set()
    stack: set[str] = set()
    missing: list[str] = []
    cycles: list[str] = []
    subs: dict[str, list[str]] = collections.defaultdict(list)
    events: set[str] = set()
    dispatch: set[str] = set()

    def visit(rel: str, origin: str = "entry") -> None:
        key = rel.replace("\\", "/").strip('"').casefold()
        if key in stack:
            cycles.append(f"{origin}: {rel}")
            return
        if key in visited:
            return
        path = paths.get(key)
        if path is None:
            missing.append(f"{origin}: {rel}")
            return
        visited.add(key)
        stack.add(key)
        for i, line in enumerate(read_lines(path), 1):
            location = f"{path.relative_to(root).as_posix()}:{i}"
            if m := INCLUDE.match(line):
                visit(m.group(1), location)
            if m := SUB.match(line):
                subs[m.group(1).casefold()].append(location)
            if m := EVENT.match(line):
                events.add(m.group(1).casefold())
            if m := DISPATCH.match(line):
                dispatch.add(m.group(1).casefold())
        stack.remove(key)

    visit(entry)
    duplicates = {k: v for k, v in subs.items() if len(v) > 1}
    # Some legacy dispatches are dynamic or use special parameters; advisory only.
    missing_handlers = sorted(events - {s.removeprefix("event_") for s in subs if s.startswith("event_")})
    dispatch_without_event = sorted(dispatch - events - {"flush"})
    print(f"{entry}: {len(visited)} files, {len(subs)} unique subs, {len(events)} events")
    for label, items in (("missing includes", missing), ("include cycles", cycles), ("duplicate subs", [f"{k}: {', '.join(v)}" for k, v in duplicates.items()])):
        print(f"  {label}: {len(items)}")
        for item in items:
            print(f"    {item}")
    print(f"  advisory events without convention-matching handlers: {', '.join(missing_handlers) or 'none'}")
    print(f"  advisory dispatch without declared event: {', '.join(dispatch_without_event) or 'none'}")
    return int(bool(missing or cycles or duplicates))


def compare(root: Path) -> None:
    print("\nE3 vs E3X named-sub inventory (names only; not compatibility or performance proof):")
    for pair in PAIR:
        def definitions(prefix: str) -> set[str]:
            p = root / "e3 Includes" / f"{prefix}_{pair}.inc"
            return {m.group(1).casefold() for line in read_lines(p) if (m := SUB.match(line))}
        a, b = definitions("e3"), definitions("e3x")
        print(f"  {pair}: E3={len(a)} E3X={len(b)} shared={len(a & b)} E3X-only={len(b-a)}")
        if b-a:
            print("    " + ", ".join(sorted(b-a)))


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--entry", action="append", default=[], help="Macro under Macros/ (repeatable)")
    parser.add_argument("--compare", action="store_true", help="Also inventory paired E3/E3X includes")
    parser.add_argument("--root", type=Path, default=Path(__file__).resolve().parents[1] / "Macros")
    args = parser.parse_args()
    status = 0
    for entry in args.entry or ["e3.mac"]:
        status |= audit(args.root, entry)
    if args.compare:
        compare(args.root)
    return status


if __name__ == "__main__":
    sys.exit(main())
