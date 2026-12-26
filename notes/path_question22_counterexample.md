# A possible counterexample to Question 22 of the burning-game paper

Date: 2026-12-26

Source: arXiv:2409.11328v2, Section 5, Question 22.

Question 22 (attributed to Janko Gravner) asks whether

\[
b_g(P_n)=
\begin{cases}
\left\lceil\sqrt{2n+1}-1\right\rceil,
& \text{if } n=\frac{k(k+1)}2+1 \text{ for some } k\ge 2,\\[4pt]
\left\lceil\sqrt{2n+\frac14}-\frac12\right\rceil,
& \text{otherwise.}
\end{cases}
\]

The special values in the first case are
\(4,7,11,16,22,29,\ldots\), so \(n=12\) is not special.

## P12 has value 4

The lower bound from Theorem 15 of the same paper gives

\[
b_g(P_{12})\ge
\left\lceil\sqrt{2\cdot 12+1}-1\right\rceil
=
\left\lceil 5-1\right\rceil=4.
\]

It remains to give Burner a strategy that finishes within four rounds.

Label the vertices of \(P_{12}\) by \(0,1,\ldots,11\) in order.

- Round 1: Burner burns vertex \(4\).
- Round 2: the fire spreads to \(3,4,5\); Staller chooses one of
  \(0,1,2,6,7,8,9,10,11\).
- Round 3: Burner responds as follows.

| Staller's round-2 vertex | Burner's round-3 vertex |
|---:|---:|
| 0, 1, or 2 | 9 |
| 6, 7, or 8 | 10 |
| 9 or 10 | 0 |
| 11 | 0 |

In every case, after Burner's round-3 move and the round-4 spreading phase,
at most one vertex remains unburned.  Staller can burn at most that one vertex
in round 4, so the game ends in at most four rounds.

Therefore \(b_g(P_{12})\le 4\).  Combined with the lower bound,
\[
b_g(P_{12})=4.
\]

The displayed formula in Question 22 predicts, for \(n=12\) (not special),
\[
\left\lceil\sqrt{2\cdot 12+\frac14}-\frac12\right\rceil
=
\left\lceil 4.924\ldots-0.5\right\rceil
=
5,
\]
which contradicts \(b_g(P_{12})=4\).

## Additional note

The exact solver also gives \(b_g(P_{23})=6\), while Question 22 predicts
\(\lceil\sqrt{46.25}-0.5\rceil=7\).

## Status

This is a **candidate counterexample** based on the paper's stated formula.
It should be independently checked against the paper's definitions and,
ideally, communicated to the authors before being treated as a final result.
The direct P12 strategy above does not rely on the minimax code.
