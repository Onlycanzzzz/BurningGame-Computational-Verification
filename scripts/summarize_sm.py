#!/usr/bin/env python3
"""Summarize state_machine.exe CSV output."""
from __future__ import annotations

import csv
import sys
from collections import defaultdict
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
DATA = ROOT / "data"


def read_input_orders(path: Path) -> list[int]:
    lines = path.read_text(encoding="ascii").splitlines()
    it = iter(lines)
    t = int(next(it))
    orders = []
    for _ in range(t):
        n, m = map(int, next(it).split())
        orders.append(n)
        for _ in range(m):
            next(it)
    return orders


def load(csv_path: Path, orders: list[int]) -> dict[int, dict]:
    rows = list(csv.DictReader(csv_path.open(encoding="utf-8")))
    by_graph = defaultdict(dict)
    for r in rows:
        gid = int(r["graph"])
        by_graph[gid][r["starter"]] = r
    out = {}
    for gid, d in by_graph.items():
        # Both starters should have the same raw/after counts.
        b, s = d["B"], d["S"]
        out[gid] = {
            "n": orders[gid - 1],
            "value_b": int(b["value"]),
            "value_s": int(s["value"]),
            "raw": int(b["raw_states"]),
            "after": int(b["after_states"]),
            "burner_states": int(b["burner_states"]) + int(s["burner_states"]),
            "burner_multi": int(b["burner_multi"]) + int(s["burner_multi"]),
            "staller_states": int(b["staller_states"]) + int(s["staller_states"]),
            "staller_multi": int(b["staller_multi"]) + int(s["staller_multi"]),
            "fixed_burner_ok": int(b["fixed_burner_val"]) == int(b["value"])
            and int(s["fixed_burner_val"]) == int(s["value"]),
            "fixed_staller_ok": int(b["fixed_staller_val"]) == int(b["value"])
            and int(s["fixed_staller_val"]) == int(s["value"]),
            "fixed_burner_raw": (int(b["fixed_burner_raw"]) + int(s["fixed_burner_raw"])) / 2,
            "fixed_burner_after": (int(b["fixed_burner_after"]) + int(s["fixed_burner_after"])) / 2,
            "fixed_staller_raw": (int(b["fixed_staller_raw"]) + int(s["fixed_staller_raw"])) / 2,
            "fixed_staller_after": (int(b["fixed_staller_after"]) + int(s["fixed_staller_after"])) / 2,
        }
    return out


def summarize(name: str, data: dict[int, dict]) -> None:
    by_n = defaultdict(list)
    for gid, r in data.items():
        by_n[r["n"]].append(r)
    print(f"\n== {name} ==")
    print("n  graphs  avg_raw  max_raw  avg_after  max_after  avg_ratio  "
          "avg_fb_raw  avg_fb_after  avg_fs_raw  avg_fs_after")
    for n in sorted(by_n):
        rows = by_n[n]
        avg_raw = sum(r["raw"] for r in rows) / len(rows)
        avg_after = sum(r["after"] for r in rows) / len(rows)
        ratio = avg_raw / avg_after if avg_after else 0
        avg_fb_raw = sum(r["fixed_burner_raw"] for r in rows) / len(rows)
        avg_fb_after = sum(r["fixed_burner_after"] for r in rows) / len(rows)
        avg_fs_raw = sum(r["fixed_staller_raw"] for r in rows) / len(rows)
        avg_fs_after = sum(r["fixed_staller_after"] for r in rows) / len(rows)
        print(
            f"{n:>2} {len(rows):>6} {avg_raw:>9.1f} {max(r['raw'] for r in rows):>8} "
            f"{avg_after:>9.1f} {max(r['after'] for r in rows):>9} {ratio:>8.2f} "
            f"{avg_fb_raw:>10.1f} {avg_fb_after:>12.1f} "
            f"{avg_fs_raw:>10.1f} {avg_fs_after:>11.1f}"
        )
    total_states = sum(r["burner_states"] + r["staller_states"] for r in data.values())
    multi = sum(r["burner_multi"] + r["staller_multi"] for r in data.values())
    fb_ok = all(r["fixed_burner_ok"] for r in data.values())
    fs_ok = all(r["fixed_staller_ok"] for r in data.values())
    print(f"states total={total_states}, multi-opt states={multi} ({multi/total_states:.1%})")
    print(f"fixed Burner policy matches exact: {fb_ok}")
    print(f"fixed Staller policy matches exact: {fs_ok}")


def main() -> None:
    path_orders = read_input_orders(DATA / "sm_paths.in")
    path_rows = load(DATA / "sm_paths.csv", path_orders)
    summarize("paths", path_rows)
    N = int(sys.argv[1]) if len(sys.argv) > 1 else 14
    spider_orders = read_input_orders(DATA / f"sm_spiders_n{N}.in")
    spider_rows = load(DATA / f"sm_spiders_n{N}.csv", spider_orders)
    summarize(f"3-leg spiders, n<= {N}", spider_rows)

    # Compare path and spiders at orders present in both.
    print("\n== path vs spider average raw/after ==")
    path_by_n = {r["n"]: r for r in path_rows.values()}
    for n in sorted(set(path_by_n) & set(r["n"] for r in spider_rows.values())):
        p = path_by_n[n]
        ss = [r for r in spider_rows.values() if r["n"] == n]
        print(
            f"n={n:>2} path raw/after={p['raw']}/{p['after']} "
            f"spider avg raw/after="
            f"{sum(r['raw'] for r in ss)/len(ss):.1f}/{sum(r['after'] for r in ss)/len(ss):.1f}"
        )


if __name__ == "__main__":
    main()
