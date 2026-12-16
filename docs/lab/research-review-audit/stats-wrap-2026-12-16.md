# Release wrap-up statistics: RP-208, RP-310, RP-277, RP-305, RP-414

Date: 2026-12-16 (EST). These are doc-only research checks. Nothing was built, committed or pushed. The only program run
was `C:/GIT/MidiGenesis-tmp/research-studio-3190b5597/midigenesis_ws.exe studio stats paired|adjust|describe`, with
QT_QPA_PLATFORM=offscreen and a 60 s timeout per call. Everything else was done with `python -I` scripts in this folder
that use only the standard library and import nothing from the repository.

I opened no raw request log, no MidiGenesis-out path and no path containing "holdout". I recounted no R-1..R-6 medians.
E43 and E63: not_run, holdout_sealed.

Sources were read from `main` (via `git show main:`) and from the research-paper worktree (research/paper 12d6b5154). The
item texts come from `docs/lab/paper/ledger.json`, which was read and not edited.

Files in this folder:

| File | Contents |
|---|---|
| `newcombe_check.py`, `newcombe_check.json` | RP-208 and RP-310 |
| `sym_variant.txt` | Rejected reading of method 10 |
| `g_m10.json`, `g_m8.json` | Copies of the oracle goldens |
| `power_recheck_rp277.py`, `power_recheck_rp277.json` | RP-277 |
| `wilcoxon_20000.txt` | RP-277 Wilcoxon power at 20,000 repetitions |
| `adjust_holm*.json`, `paired_mde_*.json` | RP-277 product cross-checks |
| `rp305_check.py`, `rp305_check.json` | RP-305 |
| `association-table.json`, `association-matrix.capture.json` | Copies of the RP-305 test data and product capture |
| `rp414_fixtures.py`, `rp414_fixtures.json` | RP-414 fixtures |
| `rp414_cluster_bounds.txt` | RP-414 cluster-level bounds |
| `describe.json` | Output of `studio stats describe` |

---

## RP-208: Method 10 independent check against Newcombe Table III

Acceptance: "All Table III rows reproduced within stated rounding by research code independent of MG-1129; RC1 text still
says method 8".

**What was checked**

- A third research implementation, `newcombe_check.py`, written from the published definitions only:
  - Wilson score limits for each margin, square-and-add with phi.
  - Method 10 replaces the phi numerator A = eh - fg by max(A - n/2, 0) when A > 0.
  - phi = 0 when the margin product is 0.
  - 50-digit Decimal arithmetic.
- It was compared with the printed Table III values for 18 rows and methods 8 and 10, at three values of z: 1.959964,
  1.96 and 1.959963984540054.
- The printed values are b11's transcription, as carried in `rp208-method10-table3-check.md` §3.2 and in
  `tests/r6/stats/effects_reference.json`. No copy of the paper exists in `docs/lab/pdf` or in the MG-doc index, so the
  printed values themselves could not be re-read; task T012 stays open.

**Results**

- **Against the printed table** (tolerance 0.00005 per limit):
  - Method 8: 18/18 rows; largest difference 0.0000488.
  - Method 10: 17/18 rows. The same holds at all three z values.
  - The one miss is the known slip cell, (1, 97, 1, 1), method 10 lower limit: computed 0.873672, printed 0.8736,
    difference 0.0000722.
- **Why the slip cell is a slip**:
  - For that row eh = 1 < fg = 97, so method 10 equals method 8 by definition, and method 8 is printed 0.8737.
  - I tested another reading, a symmetric correction min(A + n/2, 0) when A < 0 (`sym_variant.txt`). It moves all four
    negative-phi rows away from the printed values (for example (36, 12, 2, 0) gives 0.0645 against a printed 0.0569).
    That reading is rejected, and the one-sided rule stands.
- **MG-1129 goldens** (`tests/oracles/stats_methods/contract/goldens/newcombe_paired_score.json` and `_m8.json`): all 14
  non-empty cases (7 method 10, 7 method 8) equal my 50-digit values once rounded to double. The relative difference is
  0.0.
- **MG-1129 product**:
  - The ledger on main records MG-1129 as state pass from gate run 20261212T070549Z (source 5bb6d3c08).
  - In that run, `governance.r6_stats_effects`, `governance.r6_stats_parity`, `governance.r6_stats_parity_native` and
    `oracle.stats_methods_contract` all passed (`test-release.log`: 2293/2293).
  - `test_effects.py` checks the product's Python `paired_risk_difference(_m10)` against all 35 non-null printed limits
    at 4 decimals. The slip cell is null there. The C++ code is tied to the Python code through the parity tests.
  - I did not run the product's method-10 path myself: it sits in `studio stats proportion`, which is outside the
    allowed commands. The product comparison therefore rests on the gate record, not on a fresh run.
- **RC1 label receipt** (deviation 001 §208-1: four plain `grep -n -i -F` searches over manuscript.md and
  technical-report.md, research/paper 12d6b5154):
  - 0 RC1 paired intervals are labelled method 10.
  - Every method-10 value in the study table (manuscript.md:1464-1472) stands beside a method-8 value.
  - technical-report.md:700/746/878/913 are the true method-10 X2 post hoc values (history).
  - Minor: manuscript.md:1483 gives a pooled T1+RR-1 interval "by method 10" alone, and an RR-1+P3 interval with no
    method label. These are post-RC1 pooled descriptive rows, not RC1 intervals. Still, limitation 14 (lines 1956-1957)
    says a method-10 value appears only beside a method-8 value. Add the method-8 value or say why it is omitted.

**Verdict: met.** The research code reproduces every transcribed Table III cell except the named slip cell, and RC1 text
still says method 8. Open: T012, re-checking the slip cell against a cached copy of the paper. Until then the cell is
labelled "printed or transcribed slip".

---

## RP-310: Oracle independence for method 10

Acceptance: "Method 10 is checked against a published table with code written independently of the product fix."

**What was checked**

- The product fix and the engineering oracle, side by side:

  | | Product fix | Engineering oracle |
  |---|---|---|
  | Code | `src/analysis/stats/experiment_stats_proportion.cpp:225-261` | `tests/oracles/stats_methods/proportion.cpp:158-204` |
  | Commit | fa4c79709, 11:46 EST | 51573dd8c, 11:50 EST |

- The oracle is separate code:
  - Its own Wilson function and an integer 2(eh - fg) numerator.
  - A rearranged quadratic.
  - No product link (Register.cmake:3).
  - Goldens hand-worked from exact rationals, with a published Table III anchor on each method-10 case.
- **However**, the oracle was rewritten on the same branch four minutes after the product fix, by the same author. Its
  authorship is therefore not independent of the fix.
- The research side is independent. Three implementations were written from p. 2639 alone, with no repository import:
  - the RP-208 record §3.1;
  - b98 `stats_r8.py`;
  - `newcombe_check.py`, this check.
- All three agree with each other and with the printed table (see RP-208).

**Verdict: met.** Method 10 is checked against the published table by research code written independently of the fix.
The engineering oracle alone would not meet the rule, because it was written in the same session as the fix.

A note for the paper: manuscript.md:1953 ("the engineering backlog's stats oracle repeat the same formula") is right
about the RC1 state. Since MG-1129, the oracle computes true method 10.

---

## RP-277: Power, MDE and Holm recheck

Acceptance: "A seeded standard-library script prints JSON power/MDE per entry at family and cycle Holm worst case, exact
and simulated, with trivial entries flagged."

**What was checked**

- `power_recheck_rp277.py` (seed 20261216). I wrote it without reading `power_recheck.py`, and it prints JSON. Two runs
  give byte-identical output.
- **Family size**:
  - `scripts/experiments/multiplicity_registry.json` has 16 confirmatory families with 17 members. C13-R1 is the only
    family with two members (E43, E59).
  - So the cycle Holm worst case is 0.05/17 = 0.002941, and the family worst case is 0.05, or 0.025 for C13-R1.
  - This matches the registered sentences in experiments-r6.md.
  - `docs/lab/round6/power-recheck.md` (RP-175) still says m = 18 and 0.00278. Those are stale.
- **Holm** through the product, `studio stats adjust`:
  - p = 0.00294 among 17 is adjusted to 0.04998 (rejected); p = 0.00295 is adjusted to 0.05015 (not rejected).
  - An 8-value step-down and a 2-member family (0.024 to 0.048) match hand computation.
- **Exact versus simulated**:

  | Test | Exact part | Simulated part |
  |---|---|---|
  | Binomial | Enumeration | 2,000 draws |
  | t | Noncentral t by numerical integration | 4,000 draws |
  | Wilcoxon | Exact null critical values (W+ ≥ 209 family, ≥ 245 cycle; smallest p 2^-24) and a normal approximation with exact Lehmann moments | 4,000 draws, plus 20,000 at the stated effects |
  | AUC | Hanley-McNeil analytic power | DeLong Wald simulation (600 repetitions) |

- **Product MDE cross-check**: `studio stats paired --params mde_power 0.8`, n = 24, gives d 0.547 (family) and 0.820
  (cycle).

**Results against the registered sentences (family / cycle)**

| Entry | Registered | Recheck | Flag |
|---|---|---|---|
| E02, E10, E17, E29 (Wilcoxon n 24, d 0.55) | power 0.81 / 0.36; MDE 0.55 / 0.83 | power 0.806 / 0.359 (20,000 reps); MDE 0.553 / 0.832 (sim), 0.544 / 0.830 (normal), 0.547 / 0.820 (product) | none; E02 non-trivial as registered (notes-only) |
| E31 (d 0.8) | 0.98 / 0.78 | 0.977 / 0.767 | cycle power about 0.01 high |
| E47 | "about 0.8 near 0.55" | 0.81 / 0.36; MDE 0.55 / 0.83 | no cycle-level statement |
| E03 (intersection-union over 5) | MDE per parameter 0.74 / 1.03 | 0.735 / 1.031 | non-trivial as registered |
| E04 (t, n 24) | MDE 0.52 / 0.79; power at d 0.8: 0.98 / 0.80 | exact 0.523 / 0.801; 0.984 / 0.799 | cycle MDE rounds to 0.80, not 0.79 |
| E32 | MDE 0.52 / 0.79; power at d 0.67: 0.94 / 0.60 | 0.523 / 0.801; 0.938 / 0.602 | same rounding |
| E50 (t, n 25) | MDE 0.51 / 0.77; power at d 0.8: 0.99 / 0.82 | 0.512 / 0.782; 0.987 / 0.823 | cycle MDE 0.78, not 0.77 |
| E05 (n 600, below 0.05) | power at 0.02: 0.99 / 0.85 | critical counts 20 / 15; 0.989 / 0.847 | none |
| E06 (n 300, below 0.10) | critical 21 / 16; power at 0.05: 0.95 / 0.67 | 21 / 16; 0.951 / 0.667 | none |
| E08 (n 1000, below 0.01) | p(0 losses) 4.3e-5; ≥ 580 kills; power at 0.001: 1.00 / 0.92 | 4.32e-5; 580; test alone 0.996 / 0.920 | **the support rule `loss_count == 0` holds with probability 0.999^1000 = 0.368 at a true rate of 0.001; the stated power is that of the test, not of support** |
| E52 (n 240, above 0.90) | critical 224 / 229; power 1.00 / 0.94 at 0.97, 0.90 / 0.46 at 0.95 | 224 / 229; 0.999 / 0.940 and 0.904 / 0.459 | none |
| E59 (AUC ≤ 0.75, intersection-union over 3, family alpha 0.025) | 0.80 / 0.42; per generator 0.93 / 0.75 | analytic 0.929 / 0.750 per generator, cubed 0.802 / 0.422; simulation with shared songs 0.895 / 0.74 | registered figures assume independent generators (conservative); non-trivial as registered |
| E43, E63 | - | - | not_run, holdout_sealed |
| E56, E57, E58 (reanalysis) | descriptive, no p | - | no power applies |

No registered primary is trivial by construction. The RP-175 by-construction nulls of E02, E03 and E59 were replaced in
the registry.

**Verdict: met.** The script and its JSON exist, are seeded and use only the standard library, and flags are attached.
The family and cycle worst cases are right at m = 17.

Four corrections to hand on:

1. E08's power sentence should give the probability of support under `loss_count == 0`, which is 0.37 at 0.001.
2. Three cycle MDE roundings and E31's cycle power are slightly high: E04/E32 0.80, E50 0.78, E31 0.77.
3. E47 lacks a cycle-level figure.
4. power-recheck.md's m = 18 is stale.

---

## RP-305: Independent checks of study statistics code

Acceptance: "Eigenvalues checked by an independent symmetric eigensolver or analytic small goldens; an independent copula
simulation bounds the capped-vs-uncapped shift by the larger arm's cap-stop share."

**Eigenvalues**

- `rp305_check.py` uses a different algorithm from the product's Jacobi solver: the exact characteristic polynomial
  (Faddeev-LeVerrier over Fractions), then root bisection with multiplicity detection.
- Analytic goldens from `tests/r6/metamorphic/stats/expected.json`: 2x2, tridiagonal 3 ± √3, diagonal, and rank-one
  {4, 0, 0, 0}. All are reproduced; the largest error is 1.8e-15.
- I then recomputed the Spearman matrix with pairwise deletion of `tests/r6/stats/r7/data/association-table.json` and
  compared it with the product capture `tests/r6/stats/r7/captures/association-matrix.json`:
  - The eigenvalues (3.83693, 0.14302, 0.04324, -0.02320) agree within 4.4e-15. The negative eigenvalue from pairwise
    deletion is reproduced.
  - Participation ratio 1.0851211 in both; Kaiser count 1 in both.
- Existing coverage: the product's `governance.r6_construct_stats` checks the Python Jacobi solver against the same
  analytic goldens at 1e-9, and C++ is tied to it by parity.

**At-cap estimand**

- My own Gaussian copula of (success latent, log cost):
  - log-cost SD 0.55, ceiling C = 1;
  - 3 success-rate pairs × 4 median-cost pairs × 5 dependence settings (ρ 0, ±0.95, mixed signs);
  - 20,000 per arm; 60 rows.
- **Analytic bound**:
  - d* = P(success and not capped), so d* - d = P(S_P ∧ C_P) - P(S_T ∧ C_T).
  - That lies in [-capT, capP], so |d* - d| ≤ max(capT, capP) for any joint distribution.
- **Simulation**:
  - 60/60 rows are within the bound.
  - The bound is tight: the largest |shift| / larger share is 1.00, reached at ρ = ±0.95.
  - In rows whose larger share is ≤ 0.05, the largest |shift| is 0.0488, at a share of 0.0491.
  - So "at most 0.046 where G1 holds" is right only if G1 itself caps the larger share at 0.046. The shift can equal the
    share.
- Not checked: the "pilot band OC" mentioned in the finding. It is not in the acceptance text, and its definition lives in
  design files I did not open.

**Verdict: met.** Both checks are independent of the product code and agree with it.

---

## RP-414: Count independent units, not dependent cells

Acceptance: "Reanalysis of each paired comparison states its unit, collapses identical-output arms, and gives a
cluster-level interval beside the cell-level one; a planted collapse fixture is detected and an identical-distribution
fixture holds type I error."

**Fixtures** (`rp414_fixtures.py`, through `studio stats paired`, 400 repetitions, seed 20261216)

- **Identical-distribution fixture**: 12 briefs × 5 seeds, ICC 0.5, no true shift.

  | Analysis | Two-sided type I error at 0.05 | 95% HL coverage |
  |---|---|---|
  | Cell level: Wilcoxon on 60 cells, cell bootstrap | 0.233 | 0.765 |
  | Brief level: Wilcoxon on 12 brief means, cluster bootstrap | **0.0475 (holds; MC SE about 0.011)** | 0.93 |

  The cluster-bootstrap coverage of 0.93 is slightly under 0.95 with only 12 clusters. That is the registered
  COVERAGE_TARGET of 0.93.
- **Planted collapse fixture**: arm B gives realised notes identical to arm A in every cell, and arm C reuses one
  realisation per brief across its seeds.
  - The hash detector flags A = B in 60/60 cells, and C as 12 distinct realisations in 60 cells.
  - The product reports A vs B as not estimable ("no non-zero differences", 60 zeros).
  - C vs A: cell level n 60, p 1.7e-18; brief level n 12, p 4.9e-4. This is the spurious precision the finding
    describes.
- **Product finding** (for engineering, not a defect in the registered entries):
  - With `clusters`, `studio stats paired` runs its test on the flattened cells. Its p equals the cell-level p
    (confirmed). Only the HL interval uses the cluster bootstrap.
  - A brief-level test needs per-cluster means passed as `diffs`. The help text says "tests use them flattened". Anyone
    reading p from a `clusters` call gets the cell-level p.

**Reanalysis of each paired comparison**

- **Cannot be done offline under this brief.** Arm collapse and true cluster-level intervals need per-cell outputs and
  per-prompt pairing. Those live in run folders and result files outside the allowed sources (raw logs and MidiGenesis-out
  were not opened).
- What can be given from the published aggregates is a worst-case prompt-level bound (`rp414_cluster_bounds.txt`):
  - Unit: prompt. The manuscript (lines 1483-1485) says T1, T1b, RR and P3 share the same 30 development prompts.
  - m = pairs per prompt. Worst-case design effect m (ICC 1), so each half-width is multiplied by √m.

  | Row | Cell-level 90% | m | Worst-case prompt-level |
  |---|---|---|---|
  | T1 | 0.207 to 0.420 | 2 | 0.161 to 0.463 |
  | T1b medium | 0.062 to 0.222 | 2 | 0.033 to 0.259 |
  | T1b high | 0.135 to 0.411 | 1 | unchanged |
  | RR-1 | 0.158 to 0.426 | 2 | 0.099 to 0.478 |
  | P3 | 0.240 to 0.418 | 4 | 0.147 to 0.503 |
  | T1 + RR-1 | 0.218 to 0.392 | 4 | 0.128 to 0.476 |
  | RR-1 + P3 | 0.244 to 0.395 | 6 | 0.131 to 0.501 |

  Every bound stays above 0. O and P2 use different briefs with unstated prompt counts, so they get no bound.

**Verdict: not met.** The two fixture parts are met: the planted collapse is detected, and type I error is held at the
brief level. The per-comparison reanalysis (arm collapse plus a cluster-level interval from per-prompt data) cannot be
done offline without the per-cell result files. It needs a run with access to those files, or engineering's E11/T1
result tables. The worst-case bounds above are the offline substitute.
