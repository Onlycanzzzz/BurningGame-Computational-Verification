# Candidate potential test results

Date: 2026-12-26

## Method

For every reachable state `(mask, turn)` of a graph:

1. compute the exact optimal moves from `BurningGame::optimal_moves`;
2. for every legal move `v`, compute the after-spread state
   `s_next = spread(spread(mask) | {v})`;
3. evaluate a candidate potential `Phi(s_next)`;
4. let the candidate choose the minimum for Burner and the maximum for Staller;
5. compare the candidate-best move set with the exact optimal move set.

Metrics:

- `match_any`: candidate-best set intersects the exact optimal set;
- `match_exact`: candidate-best set equals the exact optimal set;
- `cand_subset`: every candidate-best move is exact-optimal;
- `det_ok`: the smallest-index candidate-best move is exact-optimal;
- `singleton*`: states where the candidate has a unique best move and whether it
  is exact-optimal.

`Phi` is evaluated after the move and the following spread.  This avoids
needing a distance value at the initial empty burned set.

## Data

- Paths `P_4 ... P_12`: 880 states for each turn.
- 3-leg spiders `4 <= n <= 12` (41 shapes): 7446 states for each turn.
- Separately checked first moves of `P_12` and `P_16` (both are known to have
  non-center optimal Burner first moves).

## Selected all-state results

### Paths, n <= 12

| candidate | turn | match_any | match_exact | cand_subset | det_ok |
|---|---|---:|---:|---:|---:|
| dist | B | 99.89% | 64.32% | 99.43% | 99.66% |
| dist | S | 99.77% | 68.98% | 99.77% | 99.77% |
| height(2) | B | 99.89% | 64.77% | 99.89% | 99.89% |
| height(2) | S | 99.77% | 68.75% | 99.77% | 99.77% |
| parity(1) | B | 99.89% | 65.45% | 99.43% | 99.66% |
| parity(1) | S | 100.00% | 70.11% | 99.77% | 99.89% |
| center_leaf(0.5,0) | B | 99.20% | 58.64% | 99.20% | 99.20% |
| center_leaf(0.5,0) | S | 99.77% | 66.93% | 99.77% | 99.77% |

### Three-leg spiders, n <= 12

| candidate | turn | match_any | match_exact | cand_subset | det_ok |
|---|---|---:|---:|---:|---:|
| dist | B | 99.99% | 65.40% | 99.91% | 99.99% |
| dist | S | 99.74% | 67.82% | 99.68% | 99.69% |
| height(2) | B | 99.96% | 65.19% | 99.96% | 99.96% |
| height(2) | S | 99.74% | 67.50% | 99.73% | 99.74% |
| parity(1) | B | 99.97% | 65.81% | 99.77% | 99.89% |
| parity(1) | S | 99.80% | 69.84% | 99.65% | 99.70% |
| center_leaf(0.5,0) | B | 99.60% | 59.76% | 99.54% | 99.60% |
| center_leaf(0.5,0) | S | 99.80% | 66.59% | 99.72% | 99.79% |

## First-move results

### Paths P4..P12, 9 graphs per turn

- `dist` Burner: `match_any` 8/9, `det_ok` 8/9;
- all tested candidate variants also fail the Burner first move on `P_12`;
- Staller: all tested variants get 9/9 `match_any`.

### P12 and P16 specifically

All tested candidates (distance, height, component size, component level,
center/leaf, parity) get **0/1** on the Burner first move of both `P_12` and
`P_16`.

So none of these terms fixes the "distance prefers center" problem.

### Spiders n <= 12, 41 graphs per turn

- Burner:
  - `dist`: `match_any` 40/41, `det_ok` 40/41;
  - `height(2)`: `match_any` 38/41, `det_ok` 38/41 (worse);
  - `center_leaf` variants are worse (36--40/41).
- Staller:
  - `dist`: `match_any` 32/41, `det_ok` 32/41;
  - `height(2)`: `match_any` 41/41, `det_ok` 41/41;
  - `center_leaf` variants: 35--38/41.

The height term helps Staller's first move substantially but hurts Burner's.
This suggests that a single additive vertex weight may not serve both sides.

## Interpretation

1. **The all-state numbers are misleadingly high.**  Candidate-best sets very
   often intersect the exact optimal set (about 99.7--100%), because both sets
   are large due to ties.  Exact set equality is only about 64--70%.
2. **The deterministic smallest-index rule looks good on all states**
   (about 99.6--100%), but this is not structural: it may be an artifact of
   label/tie-breaking.  More importantly, it fails on the first move of
   `P_12` and `P_16` for every tested candidate.
3. **Distance alone is not repaired by simple height/size/center/leaf/parity
   additions.**  The key Burner first-move failure persists.
4. **Staller may need a different potential from Burner.**  Adding component
   height improves Staller on spiders but worsens Burner.
5. **A pure additive vertex potential is probably not enough.**  The next
   meaningful candidate is a minimax/response term, or a two-potential scheme
   (one for Burner, one for Staller).

The detailed failure-state classification is in
[failure_analysis.md](failure_analysis.md).

## Reproduction

```text
g++ -O2 -std=c++17 -o candidate_test src/candidate_test.cpp
candidate_test < data/sm_paths_n12.in > data/candidate_paths.csv
candidate_test < data/sm_spiders_n12.in > data/candidate_spiders_n12.csv
candidate_test < data/sm_p12.in > data/candidate_p12.txt
candidate_test < data/sm_p16.in > data/candidate_p16.txt
```

## Open items

- Add `P_13..P_16` all-state tests, not just first moves.
- Add component-height and component-size terms with a broader parameter sweep.
- Test a minimax state potential rather than a sum of vertex weights.
- Test whether separate Burner/Staller potentials explain the first-move
  asymmetry.
- Try to find a structural invariant that predicts the `P_12`/`P_16` first
  move.
