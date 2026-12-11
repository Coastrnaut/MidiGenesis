# Part a-round8-round7: missing and partly-done ideas

Scope: docs/lab/round8/ (2 files) and docs/lab/round7/ (10 files), read at 58868b246. Ids R-IDEA-0001..0074.
Full rows are in ideas.tsv. Only "missing" and "partly done" rows are listed here, grouped by theme.

## Independent C++ oracles (Round 8, F33/F34)

The stats and theory oracles exist on main (tests/oracles/stats_methods, tests/oracles/theory), but their ledger
records (MG-1047..1050) are still pending and several rules are only partly met.

- **R-IDEA-0002 (partly done)**: separate algorithms. The theory key estimator uses the same procedure as the product
  and waits for research's "R2 exception" ruling.
- **R-IDEA-0003 (partly done)**: published-table goldens. The stats oracle was written from the author's memory with
  no paper opened, so the goldens are not yet anchored to published tables, and research has not hand-checked them.
- **R-IDEA-0004 (partly done)**: parity before removal. A three-way parity check and a native parity test exist. The
  Python governance.r6_stats_parity is still registered, and some methods are not in the oracle (TOST, Kendall tau-b,
  rank-biserial, eigen/MTMM).
- **R-IDEA-0005 (partly done)**: no shared tables. The key-profile table is shared with the product, typed from the
  definitions file rather than the publication, and too short for the long-literal guard to see.
- **R-IDEA-0006 (partly done)**: stated tolerances. The tolerances are fixed, but the parity logs do not name the
  ucrtbase or glibc version.
- **R-IDEA-0007 (partly done)**: research review before implement. The protocols leave items for research to check
  or rule on, and no RP id holds that review.
- **R-IDEA-0010 (partly done)**: bootstrap. The Monte Carlo check exists. The exact check against the product's
  resample indices cannot run, because the product exports no indices. That leaves the quantile off-by-one risk
  against the product unchecked.
- **R-IDEA-0011 (missing)**: a different eigenvalue method from the product's Jacobi. jacobiEigenvalues,
  effectiveNumber and MTMM are "not in the oracle, follow-up", with no id.

## Retiring research-owned Python (Round 8, Q4/Q7)

- **R-IDEA-0013 (partly done)**: the rerun-and-compare step before research deletes a docs/lab tool. The engineering
  side is MG-1017. The ledger says the research deletion "is research work, not an MG id", so nothing tracks it.
- **R-IDEA-0014 (partly done)**: retiring the one-off studies. Each file's retire disposition is recorded, but no id
  does the retirement or writes the path/commit/sha256 index.

## Experiment Python to C++ (Round 7 carry-over)

- **R-IDEA-0033 (partly done)**: mg_evidence covers the pipeline, but evidence.py (1868 lines), run_experiment.py,
  studio.py, validity.py (3846) and corpus.py remain. The rest waits on MG-1082 and MG-1084.
- **R-IDEA-0044 (partly done)**: the C++ runner is about 2.5x slower. This is noted in the backlog (W02) only, with no
  MG id.

## Track C equivalence leftovers

- **R-IDEA-0054 (missing)**: the open limitations D2 (full-D E04), D8 (E17 record vs seam-table, T015), D14 (E44
  480-row case), D17 (E50 full-S in CTest) and D18 (E51 planted agreement cases) are disclosed as deviations. No id
  closes them for a later run.
- **R-IDEA-0056 (partly done)**: the E15 stack-overflow recheck relies on the gate build passing, and the C22 key
  reading is not ported. No id covers the port.

## Run provenance and custody

- **R-IDEA-0038 (partly done)**: the call-provenance check (C2/FZ-06) is a manual checklist step. No automated check
  marks a run not_run / provenance_mismatch.
- **R-IDEA-0047 (partly done)**: the private copy of the bin-root release folder could not be verified from this
  repository (the custody repository is out of scope here).
- **R-IDEA-0060 (partly done)**: quiet windows and agent-count logging exist. The 1.5x-gate-time throttle signal does
  not appear anywhere.
- **R-IDEA-0062 (partly done)**: two-figure budgeting (worst-case reservation plus expected spend) appears in the
  400 USD study rule, but no per-arm pre-check exists.

## Records

- **R-IDEA-0043 (missing)**: the MG-965 wording note. Amendment 003 still says studio.py stays byte-unchanged, which
  became untrue after fa57165b3. This is a small, reversible record fix.

## Round 7 study design (not activated)

- **R-IDEA-0064 (missing)**: S2, roles vs a single agent, with per-role matched accounting. It is still a
  precision-only candidate (CS-7) with no id.
- **R-IDEA-0066 (missing)**: S4, plan vs seed sensitivity, with plan-variant generation. It is a cheap candidate
  (CS-4, 0-40 USD) with no id.
- **R-IDEA-0069 (missing)**: S7 section-aware planning, S8 album bible and S10 edit safety. They are candidates only.
- **R-IDEA-0070 (partly done)**: the common study protocol (brief as the unit, ITT, one Holm family, independent
  checker, sealed new briefs, mechanism-first arm pairs). Parts were reused in the 400 USD study and RP-031, but there
  is no activated Round 7 study.
