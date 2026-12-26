#!/usr/bin/env python3
"""Make a minimax/state_machine input file for 3-leg spiders up to order N."""
from __future__ import annotations

import csv
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
DATA = ROOT / "data"

def main() -> None:
    N = int(sys.argv[1]) if len(sys.argv) > 1 else 14
    src = DATA / "spiders_3legs_n25.csv"
    rows = [r for r in csv.DictReader(src.open(encoding="utf-8")) if int(r["n"]) <= N]
    lines = [str(len(rows))]
    for r in rows:
        n = int(r["n"])
        lines.append(f"{n} {n-1}")
        for edge in r["edges"].split(";"):
            u, v = edge.split("-")
            lines.append(f"{u} {v}")
    out = DATA / f"sm_spiders_n{N}.in"
    out.write_text("\n".join(lines) + "\n", encoding="ascii")
    print(f"wrote {out} with {len(rows)} spiders")

if __name__ == "__main__":
    main()
