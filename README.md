# Burning game computational package

Date: 2026-12-26

Repository: <https://github.com/Onlycanzzzz/BurningGame-Computational-Verification>

This folder collects the code, data, and notes produced during the
investigation of the burning game on paths and the associated Question 22 of
arXiv:2409.11328v2.

## Main result represented in the data

- The exact values of \(b_g(P_n)\) and \(b_g'(P_n)\) are tabulated for
  \(1\le n\le 26\).
- Question 22 of the paper predicts \(b_g(P_{12})=5\), while the exact value is
  \(b_g(P_{12})=4\).
- It also predicts \(b_g(P_{23})=7\), while the exact value is
  \(b_g(P_{23})=6\).
- A human-checkable four-round Burner strategy for \(P_{12}\), together with the
  paper's lower bound \(b_g(P_{12})\ge 4\), is recorded in
  `notes/path_question22_counterexample.md`.

**Scope note.** This refutes the specific formula in Question 22 as written.
It does not yet determine \(b_g(P_n)\) for all \(n\); that remains a larger
problem.

## Folder layout

```text
BurningGame_Project/
├── paper/
│   ├── The Game Burning Number of P_{12}.tex
│   ├── The Game Burning Number of P_{12}.pdf
│   ├── The Game Burning Number of P_{12}.bbl
│   └── references.bib
├── src/
│   ├── burning_game.hpp       # exact minimax engine
│   ├── minimax.cpp            # value / path / trace CLI
│   ├── verify.cpp             # small tests
│   ├── state_machine.cpp      # Burner/Staller policy extraction
│   └── candidate_test.cpp     # candidate potential tests
├── scripts/
│   ├── make_spiders_csv.py    # generate 3-leg spider data
│   ├── make_sm_input.py       # state-machine input for spiders
│   ├── summarize_sm.py        # state-machine summaries
│   └── path_question22_data.py# regenerate path values and Q22 comparison
├── data/
│   ├── path_values_n26.csv
│   ├── spiders_3legs_*.csv
│   ├── sm_*.csv / sm_*.in
│   ├── candidate_*.csv/txt
│   └── failures_*.txt
├── notes/
│   ├── question22_data_report.md
│   ├── path_question22_counterexample.md
│   ├── state_machine_report.md
│   ├── candidate_test_report.md
│   ├── failure_analysis.md
│   ├── burning_game_candidates.md
│   └── computational_verification.tex
├── minimax.exe, verify.exe, state_machine.exe, candidate_test.exe
├── burning_game_small.py
├── AI_USAGE.md
├── MANIFEST.sha256
├── Makefile
└── LICENSE
```

The manuscript itself is under `paper/`. The source files of the referenced
paper are not redistributed here; the reference is

> N. Chiarelli, V. Iršič, M. Jakovac, W. B. Kinnersley, M. Mikalački,
> *The burning game on graphs*, arXiv:2409.11328v2.

## Reproduce

### 1. Exact path values and Question 22 comparison

```bash
python scripts/path_question22_data.py
```

This writes `data/path_values_n26.csv` and prints the two mismatches
\(n=12,23\).

### 2. Rebuild the C++ tools

```bash
g++ -O2 -std=c++17 -o minimax src/minimax.cpp
g++ -O2 -std=c++17 -o verify src/verify.cpp
g++ -O2 -std=c++17 -o state_machine src/state_machine.cpp
g++ -O2 -std=c++17 -o candidate_test src/candidate_test.cpp
```

### 3. Check the P12 value directly

```bash
minimax.exe --trace < data/p12_check.in
```

Expected output begins with `4 5`.

### 4. Rebuild the three-leg spider data and state-machine data

```bash
python scripts/make_spiders_csv.py 26
python scripts/make_sm_input.py 16
state_machine.exe < data/sm_spiders_n16.in > data/sm_spiders_n16.csv
python scripts/summarize_sm.py 16
```

### 5. Candidate-potential tests

```bash
candidate_test.exe < data/sm_paths_n12.in > data/candidate_paths.csv
candidate_test.exe < data/sm_spiders_n12.in > data/candidate_spiders_n12.csv
```

## Current status

- Exact path values: computed for \(n\le26\).
- Question 22: false as written at \(P_{12}\) (human-checkable strategy) and
  computationally at \(P_{23}\).
- Exact path values for all \(n\): still open.
- The potential-function exploration is exploratory and did not produce a
  proven potential; see `notes/candidate_test_report.md` and
  `notes/failure_analysis.md`.

## AI assistance

See `AI_USAGE.md` for a draft disclosure/acknowledgment. The author is
responsible for the final mathematical claims and any submission.
