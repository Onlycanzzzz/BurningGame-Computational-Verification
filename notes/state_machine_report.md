# State-machine extraction experiment

Date: 2026-12-26

## What was implemented

- `src/burning_game.hpp`
  - exposed `value_of(mask, turn)`, `optimal_moves(mask, turn)`,
    `spread_mask(mask)`, and `full_mask()`.
- `src/state_machine.cpp`
  - enumerates all states reachable from the initial state under arbitrary legal
    play;
  - records all optimal moves for Burner and Staller at every reachable state;
  - builds deterministic policies by choosing the smallest-index optimal move;
  - verifies each deterministic policy against all opponent moves using a
    restricted minimax;
  - runs the two deterministic optimal policies against each other
    (`--collision`).
- `scripts/make_sm_input.py` — builds input for 3-leg spiders up to order `N`.
- `scripts/summarize_sm.py` — summarizes the state-machine CSV output.

The state convention follows the original solver: a state is
`(burned mask at the end of the previous selection phase, turn)`.  During the
analysis, states with the same `(spread(mask), turn)` are counted as the same
**after-spread state**, because after the mandatory spread the legal moves and
the value depend only on that after-spread set.

## Commands

```text
python scripts/make_sm_input.py 16
state_machine.exe < data/sm_spiders_n16.in > data/sm_spiders_n16.csv
state_machine.exe --collision < data/sm_paths.in > data/sm_paths.csv
python scripts/summarize_sm.py 16
```

## Results: paths

| n | raw states | after-spread states | ratio |
|---:|---:|---:|---:|
| 4 | 9 | 6 | 1.50 |
| 8 | 77 | 37 | 2.08 |
| 12 | 559 | 179 | 3.12 |
| 16 | 3142 | 825 | 3.81 |

- All 13,666 path states: 10,045 states (73.5%) have more than one optimal
  move.
- The deterministic "smallest optimal move" Burner machine and the analogous
  Staller machine both reproduce the exact minimax value against arbitrary
  opponent moves on every tested path.
- Fixed-policy state spaces are much smaller.  For `P_16`, averaged over the
  two possible starters, fixing the Burner machine and allowing all Staller
  moves leaves 148 raw / 82 after-spread states; fixing the Staller machine and
  allowing all Burner moves leaves 259 raw / 153 after-spread states, versus
  3142 raw / 825 after-spread states when both players may choose arbitrary
  moves.

## Results: 3-leg spiders, n <= 16

There are 102 shapes.

| n | shapes | avg raw states | max raw | avg after-spread | max after-spread | avg ratio |
|---:|---:|---:|---:|---:|---:|---:|
| 8 | 4 | 81.2 | 86 | 34.8 | 37 | 2.34 |
| 10 | 7 | 225.1 | 234 | 80.4 | 84 | 2.80 |
| 12 | 10 | 585.8 | 609 | 177.6 | 184 | 3.30 |
| 14 | 14 | 1415.4 | 1511 | 381.5 | 412 | 3.71 |
| 16 | 19 | 3319.9 | 3581 | 820.9 | 906 | 4.04 |

- 223,944 states total; 163,572 (73.0%) have more than one optimal move.
- Both deterministic policies again match the exact value against arbitrary
  opponent moves in every tested spider.
- At n = 16, the 19 spider shapes average 114.8 raw / 59.5 after-spread states
  for the Burner machine against all Staller moves, and 176.4 raw / 102.4
  after-spread states for the Staller machine against all Burner moves, versus
  3319.9 raw / 820.9 after-spread states for unrestricted play.  At n = 14 the
  corresponding unrestricted average was 1415.4 raw / 381.5 after-spread.
- At equal n, path and 3-leg spiders have similar raw state counts; state count
  alone does not separate the two families.

## Example collision paths

- `P_16`, Burner starts: `4 0 12 8 15` (value 5).
- `P_16`, Staller starts: `0 8 3 13 15` (value 5).
- `T(2,3,4)` (10 vertices), Burner starts: `0 2 5 9` (value 4).
- `T(2,3,4)`, Staller starts: `2 0 4 8` (value 5).

## Observations

1. A deterministic optimal state machine exists and is easily extracted from the
   exact solver for small n.
2. The optimal policy is highly non-unique: most states have multiple optimal
   moves (about 70%).  Choosing the smallest index is arbitrary.
3. There is a real but limited first compression: merging states with the same
   after-spread mask reduces the state count by roughly a factor 3 to 4 at the
   largest tested orders.
4. State counts of paths and 3-leg spiders are not dramatically different.  A
   proof of `path ±1` will need a structural potential/ranking, not just a count
   of states.

## Limitations

- This is exact computation for small n, not a proof for all n.
- No symmetry canonicalization (path reflection, spider leg permutations) yet.
- The policy table still uses the full after-spread mask; no component/interval
  abstraction yet.
- The chosen deterministic policy is one of many; different tie-breaks may give
  different machine sizes or patterns.

## Next steps

1. Add symmetry canonicalization and count reduced state machines.
2. Use the fixed-policy state spaces (already measured) to look for a small
   strategy certificate for one side.
3. Test structural abstractions: unburned component lengths, boundary/fire
   status, distance profiles.
4. Compare these machines with the distance-weight heuristic from the earlier
   discussion; in particular P_16 shows that a distance-sum greedy chooses the
   center while an optimal Burner first move is `{4,5,10,11}`.
5. Use the extracted policies to search for a small feature-based rule and then
   for a ranking function (potential) that can be proved for all n.
