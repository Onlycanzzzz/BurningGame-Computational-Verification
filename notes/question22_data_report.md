# Question 22 data package

Date: 2026-12-26

Source: Chiarelli, Iršič, Jakovac, Kinnersley, Mikalački,
*The burning game on graphs*, arXiv:2409.11328v2.

## 1. The open question

In Section 5, Question 22 (attributed to Janko Gravner) asks whether

\[
b_g(P_n)=
\begin{cases}
\left\lceil\sqrt{2n+1}-1\right\rceil,
& \text{if } n=\frac{k(k+1)}2+1 \text{ for some } k\ge 2,\\[4pt]
\left\lceil\sqrt{2n+\frac14}-\frac12\right\rceil,
& \text{otherwise.}
\end{cases}
\]

The current paper only proves

\[
\left\lceil\sqrt{2n+1}-1\right\rceil
\le b_g(P_n)
\le
\left\lceil\sqrt{2n+\frac14}-\frac12\right\rceil,
\]

and similarly for \(b_g'(P_n)\).  The exact values are explicitly left open.

## 2. Computed path values, n = 1..26

The exact values below come from the 2-player minimax solver.  The columns
lower/upper are the two bounds from Theorem 15; `special` marks
\(n=k(k+1)/2+1\); `Q22` is the prediction of Question 22.

| n | b_g | b_g' | lower b_g | upper b_g | special | Q22 | Q=match |
|---:|---:|---:|---:|---:|---:|---:|:---:|
| 1 | 1 | 1 | 1 | 1 | 0 | 1 | yes |
| 2 | 2 | 2 | 2 | 2 | 0 | 2 | yes |
| 3 | 2 | 2 | 2 | 2 | 0 | 2 | yes |
| 4 | 2 | 3 | 2 | 3 | 1 | 2 | yes |
| 5 | 3 | 3 | 3 | 3 | 0 | 3 | yes |
| 6 | 3 | 3 | 3 | 3 | 0 | 3 | yes |
| 7 | 3 | 3 | 3 | 4 | 1 | 3 | yes |
| 8 | 4 | 4 | 4 | 4 | 0 | 4 | yes |
| 9 | 4 | 4 | 4 | 4 | 0 | 4 | yes |
| 10 | 4 | 4 | 4 | 4 | 0 | 4 | yes |
| 11 | 4 | 4 | 4 | 5 | 1 | 4 | yes |
| 12 | 4 | 5 | 4 | 5 | 0 | 5 | **NO** |
| 13 | 5 | 5 | 5 | 5 | 0 | 5 | yes |
| 14 | 5 | 5 | 5 | 5 | 0 | 5 | yes |
| 15 | 5 | 5 | 5 | 5 | 0 | 5 | yes |
| 16 | 5 | 5 | 5 | 6 | 1 | 5 | yes |
| 17 | 6 | 5 | 5 | 6 | 0 | 6 | yes |
| 18 | 6 | 6 | 6 | 6 | 0 | 6 | yes |
| 19 | 6 | 6 | 6 | 6 | 0 | 6 | yes |
| 20 | 6 | 6 | 6 | 6 | 0 | 6 | yes |
| 21 | 6 | 6 | 6 | 6 | 0 | 6 | yes |
| 22 | 6 | 6 | 6 | 7 | 1 | 6 | yes |
| 23 | 6 | 7 | 6 | 7 | 0 | 7 | **NO** |
| 24 | 7 | 7 | 6 | 7 | 0 | 7 | yes |
| 25 | 7 | 7 | 7 | 7 | 0 | 7 | yes |
| 26 | 7 | 7 | 7 | 7 | 0 | 7 | yes |

So for \(1\le n\le 26\):

- Question 22 matches 24 of 26 values;
- it fails at \(n=12\) and \(n=23\);
- \(n=12\): exact 4, Question 22 predicts 5;
- \(n=23\): exact 6, Question 22 predicts 7.

## 3. Human-checkable P12 counterexample

Theorem 15 gives \(b_g(P_{12})\ge4\).  Burner can force four rounds:

- Round 1: Burner burns vertex \(4\) on path \(0-1-\cdots-11\).
- Round 2: spread gives \(\{3,4,5\}\).  Staller may choose any of
  \(0,1,2,6,7,8,9,10,11\).
- Round 3: Burner uses the following response:

| Staller's round-2 vertex | Burner's round-3 vertex |
|---:|---:|
| 0, 1, 2 | 9 |
| 6, 7, 8 | 10 |
| 9, 10, 11 | 0 |

In each case, after the round-4 spreading phase, at most one vertex remains
unburned.  Staller can burn at most that one vertex in round 4, so the game ends
in at most four rounds.

Thus \(b_g(P_{12})=4\), which contradicts Question 22's prediction of 5.

## 4. P23

The exact solver gives \(b_g(P_{23})=6\), while Question 22 predicts 7.  This is
currently computational evidence; P12 alone is already a human-checkable
counterexample to the stated formula.

## 5. Empirical pattern near the failure positions

For the range \(n\le26\), the only values where the lower and upper bounds
differ and the exact value is not the one predicted by Question 22 are:

- \(n=12=\frac{4\cdot5}{2}+2\);
- \(n=23=\frac{6\cdot7}{2}+2\).

By contrast, \(n=17=\frac{5\cdot6}{2}+2\) has exact value 6, which is the upper
bound and matches Question 22.

So the failures are at "triangular number + 2" with even \(k\) in these two
cases, while \(k=5\) (odd) matches.  This is only a small-data pattern, not a
conjecture yet.

## 6. What is proved vs. what remains open

Proved by the data above:

- the formula in Question 22 is **false as written** at \(P_{12}\) (and P23
  computationally);
- for \(n\le26\), the exact values are listed in the table.

Not yet proved:

- exact \(b_g(P_n)\) for all \(n\);
- a corrected formula replacing Question 22;
- exact \(b_g'(P_n)\) for all \(n\).

So a paper can currently target:

1. a short counterexample note to Question 22; or
2. a full solution determining \(b_g(P_n)\) for all \(n\), which is a much larger
   project.

The P12 certificate above is independent of the minimax code and should be
checked by hand.

## 7. Files

- `data/path_values_n26.csv` — full data including bounds, Q22 prediction,
  optimal first moves for both starting players.
- `scripts/path_question22_data.py` — recomputation script.
- `notes/path_question22_counterexample.md` — the shorter P12 counterexample
  note.
- `src/minimax.cpp`, `src/burning_game.hpp` — exact solver.

## 8. Reproduce

```bash
python scripts/path_question22_data.py
```

The script writes `data/path_values_n26.csv` and prints the mismatches.
