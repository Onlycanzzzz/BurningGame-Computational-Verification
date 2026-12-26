# Failure analysis of the distance potential

Date: 2026-12-26

Candidate: `dist`

\[
w_t(v)=d_{G_0}(v,S_t),\qquad \Phi_t=\sum_{v\in G_t}w_t(v)
\]

Rule tested: Burner minimizes the next after-spread potential; Staller maximizes it.
A "failure" below means either:

- `match_any=0`: no candidate-best move is exact-optimal; or
- `match_any=1, det_ok=0`: the candidate-best set contains an optimal move,
  but the deterministic choice (smallest vertex index) is not optimal.

## Counts

| dataset | states per turn | failures | substantive (`match_any=0`) | tie-only |
|---|---:|---:|---:|---:|
| paths P4..P12 | 880 | 5 | 3 | 2 |
| 3-leg spiders n<=12 | 7446 | 24 | 20 | 4 |
| P12 alone | 559 | 4 | 3 | 1 |
| P16 alone | 3142 | 17 | 7 | 10 |

Breakdown:

| dataset | B first | B later | S first | S later |
|---|---:|---:|---:|---:|
| paths P4..P12 | 1 (substantive) | 2 (tie) | 0 | 2 (substantive) |
| spiders n<=12 | 1 (substantive) | 0 | 9 (substantive) | 10 substantive + 4 tie |
| P12 | 1 (substantive) | 1 (tie) | 0 | 2 (substantive) |
| P16 | 1 (substantive) | 10 (tie) | 0 | 6 (substantive) |

## The Burner side is nearly clean

Substantive Burner failures are only **first moves**:

- P12: optimal first moves `[4,7]`; distance picks `[5,6]`;
- P16: optimal `[4,5,10,11]`; distance picks `[7,8]`;
- T(1,1,9), n=12: optimal `[4,7,8]`; distance picks `[5,6]`.

All of them are the "center instead of slightly off-center" failure.

All later Burner failures are tie-only: the candidate-best set still contains an
optimal move; only the smallest-index tie-breaking chooses a non-optimal one.

So, on the tested data, the distance potential is a good **set-valued** guide for
Burner after the first move, but it needs a different tie-break and a special
first-move rule.

## The Staller side is much worse

The distance potential has substantive Staller failures:

- P12: two later states;
- P16: six later states;
- 3-leg spiders n<=12: nine first moves and ten later states.

The first-move failures on spiders include small shapes such as
T(1,2,4), T(2,3,4), T(1,3,6), T(1,4,5), T(2,3,5), T(3,3,4), T(1,3,7),
T(2,2,7), T(2,3,6).  In these states the distance rule chooses a far vertex,
while the exact optimal Staller move is different.

From the earlier candidate test, adding `height(2)` fixes all 41 spider
first-move Staller choices (41/41), but it worsens Burner first moves
(40/41 -> 38/41).  This points to **player-dependent potentials** rather than
one shared additive potential.

## Interpretation

1. The 99.7% aggregate is not random error.  It splits into:
   - Burner: first-move center bias + later tie-breaking;
   - Staller: genuine structural failures, especially on spider first moves.
2. The Burner and Staller sides should probably be treated separately.
3. The first-move center bias is the most important Burner failure; a
   lookahead/minimax term or a separate first-move rule is needed.
4. For Staller, a height/component term may be necessary, but it cannot simply
   be added to the Burner potential.

## Next logical steps

1. Try to prove the Burner statement with a **set-valued potential** plus a
   separate first-move lemma.
2. Extract the Staller failure states and see whether a single structural
   condition (height, component imbalance, or opponent reply) explains all of
   them.
3. Compare T and P_n by strategy coupling rather than one common vertex weight.
4. Do not tune a global formula on all states; use the failure classification to
   formulate two separate lemmas.
