#!/usr/bin/env python3
"""Generate a CSV of all 3-leg spiders up to a given order.

Usage:
    python scripts/make_spiders_csv.py [N]

N defaults to 25. The script needs networkx and a built minimax executable
in the repository root (minimax.exe or minimax).
"""

from __future__ import annotations

import csv
import subprocess
import sys
from pathlib import Path

import networkx as nx

ROOT = Path(__file__).resolve().parent.parent
DATA = ROOT / "data"


def build_spider(n: int, a: int, b: int, c: int) -> nx.Graph:
    """Center is vertex 0; the three legs have lengths a, b, c."""
    G = nx.Graph()
    G.add_node(0)
    nxt = 1
    for length in (a, b, c):
        prev = 0
        for _ in range(length):
            G.add_edge(prev, nxt)
            prev = nxt
            nxt += 1
    assert nxt == n, (n, a, b, c, nxt)
    return G


def find_minimax() -> Path:
    for name in ("minimax.exe", "minimax"):
        p = ROOT / name
        if p.exists():
            return p
    raise SystemExit("minimax executable not found; build src/minimax.cpp first")


def main() -> None:
    N = int(sys.argv[1]) if len(sys.argv) > 1 else 25
    exe = find_minimax()
    DATA.mkdir(exist_ok=True)

    rows = []
    spi_id = 0

    for n in range(4, N + 1):
        for a in range(1, n):
            for b in range(a, n):
                c = n - 1 - a - b
                if c < b:
                    continue
                G = build_spider(n, a, b, c)
                spi_id += 1

                edges = list(G.edges())
                edges_txt = ";".join(f"{u}-{v}" for u, v in edges)
                graph6 = nx.to_graph6_bytes(G, header=False).decode().strip()
                degs = sorted((d for _, d in G.degree()), reverse=True)

                rows.append(
                    {
                        "id": f"S3_{spi_id:04d}",
                        "n": n,
                        "m": n - 1,
                        "family": "spider_3legs",
                        "legs": f"{a}-{b}-{c}",
                        "edges": edges_txt,
                        "graph6": graph6,
                        "degree_sequence": " ".join(map(str, degs)),
                        "diameter": nx.diameter(G),
                        "leaves": sum(1 for d in degs if d == 1),
                    }
                )

    # Batch input for minimax: T, then n m and the edges of each graph.
    lines = [str(len(rows))]
    for r in rows:
        n = r["n"]
        lines.append(f"{n} {n - 1}")
        for edge in r["edges"].split(";"):
            u, v = edge.split("-")
            lines.append(f"{u} {v}")

    proc = subprocess.run(
        [str(exe)],
        input="\n".join(lines) + "\n",
        text=True,
        capture_output=True,
    )
    if proc.returncode != 0:
        sys.stderr.write(proc.stderr)
        raise SystemExit(f"minimax failed with exit code {proc.returncode}")

    values = [line.split() for line in proc.stdout.splitlines() if line.strip()]
    if len(values) != len(rows):
        raise SystemExit(
            f"expected {len(rows)} output lines, got {len(values)}"
        )

    for r, value in zip(rows, values):
        bg, bgp = map(int, value)
        r["b_g"] = bg
        r["b_g_prime"] = bgp
        r["b_g_prime_minus_b_g"] = bgp - bg

    fields = [
        "id",
        "n",
        "m",
        "family",
        "legs",
        "edges",
        "graph6",
        "degree_sequence",
        "diameter",
        "leaves",
        "b_g",
        "b_g_prime",
        "b_g_prime_minus_b_g",
    ]

    out_csv = DATA / f"spiders_3legs_n{N}.csv"
    with out_csv.open("w", newline="", encoding="utf-8") as f:
        w = csv.DictWriter(f, fieldnames=fields)
        w.writeheader()
        w.writerows(rows)

    # One-line summary for each n.
    summary = []
    for n in range(4, N + 1):
        part = [r for r in rows if r["n"] == n]
        max_bg = max(r["b_g"] for r in part)
        max_bgp = max(r["b_g_prime"] for r in part)
        summary.append(
            {
                "n": n,
                "num_spiders": len(part),
                "max_b_g": max_bg,
                "count_max_b_g": sum(r["b_g"] == max_bg for r in part),
                "max_b_g_prime": max_bgp,
                "count_max_b_g_prime": sum(
                    r["b_g_prime"] == max_bgp for r in part
                ),
                "min_b_g": min(r["b_g"] for r in part),
                "min_b_g_prime": min(r["b_g_prime"] for r in part),
            }
        )

    out_summary = DATA / f"spiders_3legs_summary_n{N}.csv"
    with out_summary.open("w", newline="", encoding="utf-8") as f:
        w = csv.DictWriter(f, fieldnames=list(summary[0].keys()))
        w.writeheader()
        w.writerows(summary)

    print(f"wrote {out_csv} ({len(rows)} spiders)")
    print(f"wrote {out_summary}")
    for s in summary:
        print(
            f"n={s['n']:>2}  shapes={s['num_spiders']:>2}  "
            f"max b_g={s['max_b_g']}  max b_g'={s['max_b_g_prime']}"
        )


if __name__ == "__main__":
    main()
