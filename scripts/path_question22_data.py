#!/usr/bin/env python3
"""Compute exact path values and basic data around Question 22 of arXiv:2409.11328v2."""
from __future__ import annotations

import csv
import math
import sys
from functools import lru_cache
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
DATA = ROOT / "data"
sys.path.insert(0, str(ROOT.parent))


def path(n: int):
    return [(i, i + 1) for i in range(n - 1)]


def solve_with_first_moves(n: int):
    adj = [0] * n
    for a, b in path(n):
        adj[a] |= 1 << b
        adj[b] |= 1 << a
    full = (1 << n) - 1

    @lru_cache(maxsize=None)
    def V(mask: int, turn: int) -> int:
        s = mask
        m = mask
        while m:
            b = m & -m
            v = b.bit_length() - 1
            s |= adj[v]
            m ^= b
        if s == full:
            return 1
        best = None
        un = full & ~s
        while un:
            b = un & -un
            m2 = s | b
            val = 1 if m2 == full else 1 + V(m2, 1 - turn)
            if best is None:
                best = val
            elif turn == 0:
                best = min(best, val)
            else:
                best = max(best, val)
            un ^= b
        assert best is not None
        return best

    def first_moves(starter: int):
        s = 0  # round 1 has no spreading phase
        if s == full:
            return []
        vals = []
        un = full & ~s
        while un:
            b = un & -un
            v = b.bit_length() - 1
            m2 = s | b
            val = 1 if m2 == full else 1 + V(m2, 1 - starter)
            vals.append((v, val))
            un ^= b
        best = min(x for _, x in vals) if starter == 0 else max(x for _, x in vals)
        return [v for v, val in vals if val == best]

    bg = V(0, 0)
    bgp = V(0, 1)
    return bg, bgp, first_moves(0), first_moves(1)


def ceil_sqrt(x: float) -> int:
    return int(math.ceil(x - 1e-12))


def main() -> None:
    rows = []
    for n in range(1, 27):
        bg, bgp, first_b, first_s = solve_with_first_moves(n)
        lower_bg = ceil_sqrt(math.sqrt(2 * n + 1)) - 1
        upper_bg = ceil_sqrt(math.sqrt(2 * n + 0.25) - 0.5)
        lower_bgp = ceil_sqrt(math.sqrt(2 * n + 2)) - 1
        upper_bgp = upper_bg
        special = any(n == k * (k + 1) // 2 + 1 for k in range(2, 20))
        q22 = lower_bg if special else upper_bg
        rows.append(
            {
                "n": n,
                "b_g": bg,
                "b_g_prime": bgp,
                "lower_b_g": lower_bg,
                "upper_b_g": upper_bg,
                "lower_b_g_prime": lower_bgp,
                "upper_b_g_prime": upper_bgp,
                "special_triangular_plus_1": int(special),
                "Q22_prediction": q22,
                "Q22_match_b_g": int(q22 == bg),
                "optimal_first_burner": " ".join(map(str, first_b)),
                "optimal_first_staller": " ".join(map(str, first_s)),
            }
        )

    out = DATA / "path_values_n26.csv"
    with out.open("w", newline="", encoding="utf-8") as f:
        w = csv.DictWriter(f, fieldnames=list(rows[0].keys()))
        w.writeheader()
        w.writerows(rows)

    print(f"wrote {out}")
    for r in rows:
        if not r["Q22_match_b_g"]:
            print(
                "mismatch n={n} b_g={b_g} Q22={Q22_prediction} "
                "special={special_triangular_plus_1}".format(**r)
            )


if __name__ == "__main__":
    main()
