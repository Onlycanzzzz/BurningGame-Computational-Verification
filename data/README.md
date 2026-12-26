# Spiders (three legs), `n = 4..25`

Generated with:

```bash
python scripts/make_spiders_csv.py 25
```

using the C++ minimax in the repository root.

## Files

- `spiders_3legs_n25.csv` — one row per three-leg spider with 4 ≤ n ≤ 25
  (406 shapes; 48 shapes at n = 25).
- `spiders_3legs_summary_n25.csv` — per-order summary.

## Model

Each row is a spider with center vertex `0` and three legs of lengths
`a <= b <= c`, so `n = 1 + a + b + c`. A leg of length `L` is the path
`0 - ... - leaf` with `L` edges. Vertices are 0-indexed.

## Columns

| column | meaning |
|---|---|
| `id` | `S3_0001`, ... |
| `n` | number of vertices |
| `m` | number of edges (`n - 1`) |
| `family` | `spider_3legs` |
| `legs` | `a-b-c`, with `1 <= a <= b <= c` |
| `edges` | `u-v;u-v;...` |
| `graph6` | networkx graph6 string (headerless) |
| `degree_sequence` | degrees in non-increasing order, space-separated |
| `diameter` | diameter in edges |
| `leaves` | number of degree-1 vertices |
| `b_g` | Burner-start game burning number |
| `b_g_prime` | Staller-start game burning number |
| `b_g_prime_minus_b_g` | `b_g_prime - b_g` |

`b_g` and `b_g_prime` follow the round convention of
[arXiv:2409.11328](https://arxiv.org/abs/2409.11328) and were computed by
`src/minimax.cpp`.

## State-machine experiment

- `sm_paths.in` / `sm_paths.csv` — all paths `P_4..P_16`.
- `sm_spiders_n16.in` / `sm_spiders_n16.csv` — all three-leg spiders with
  `4 <= n <= 16` (102 shapes).  Earlier runs for `n <= 14` are kept as
  `sm_spiders_n14.*`.
- `sm_summary_n16.txt` — summary produced by `scripts/summarize_sm.py 16`.
- `sm_summary_n14.txt` — earlier summary.

The columns of `sm_*.csv` are documented in
[../notes/state_machine_report.md](../notes/state_machine_report.md).

## Candidate potential tests

- `sm_paths_n12.in`, `sm_spiders_n12.in`: inputs for all-state candidate tests.
- `candidate_paths.csv`, `candidate_spiders_n12.csv`: candidate-choice metrics
  at all reachable states.
- `candidate_p12.txt`, `candidate_p16.txt`: first-move tests for `P_12` and
  `P_16`.
- See [../notes/candidate_test_report.md](../notes/candidate_test_report.md) for
  the method and interpretation.
