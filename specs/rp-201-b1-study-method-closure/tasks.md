---
description: "Tasks for RP-201 B1 study-method closure (CR-15)"
---

# Tasks: B1 study-method closure (CR-15) (RP-201)

**Input**: `specs/rp-201-b1-study-method-closure/` (spec.md, plan.md, research.md, data-model.md, contracts/st-output.md, quickstart.md)
**Tests**: script self-checks (integration accuracy) and quickstart.md. No builds, binaries or sends.
**R** = `docs/lab/research-review-audit/rp-201/`

## Phase 1: Setup

- [X] T001 Create folder R and confirm inputs: `agents-1210b/b103/dstar_r12_output.txt` (6470ba5b5) readable, 120 data rows

## Phase 2: Foundational

- [X] T002 Write `R/st_dstar_exact.py` core: standard library only (math, statistics), Phi2 by Simpson integration on [-10, h] with 4,000 intervals, rho = 0 closed form, self-checks (rho = 0 vs integral; Owen Phi2(0,0;rho) = 1/4 + asin(rho)/(2 pi)) each within 1e-9, printed on a `self-check` line; no import or copy of dstar_r12.py, stats_r8.py or st_check.py

## Phase 3: User Story 1 - ST d* re-run (P1) MVP

Goal: exact d*, lemma, G1 bound, 0.005 literal. Independent test: quickstart.md steps 1-5.

- [X] T003 [US1] Add to `R/st_dstar_exact.py`: parse the 120 rows (pT pP r rhoT rhoP mT mP and b103's d*, capT, capP, G1ok) from the b103 output file; print input file sha256; compute per row d, exact d*, c_T, c_P, d* - d, diff from b103, lemma flag, G1_exact flag ("c_T <= 0.10 and c_P <= 0.10"), within-0.005 flag
- [X] T004 [US1] Add b103 Monte Carlo SE per row: q_TP by product Simpson over (a, u) with b = r a + sqrt(1 - r^2) u; Var(D) = q_T + q_P - 2 q_TP - d*^2; SE = sqrt(Var/60,000); z = diff/SE
- [X] T005 [US1] Add the summary block with labels `rows`, `lemma holds`, `G1 rows (exact)`, `G1 max |d*-d|`, `G1 class mismatches`, `within 0.005`, `over 0.005`, `max z`, `self-check`; run `python -I st_dstar_exact.py > st_dstar_exact_output.txt` in R
- [X] T006 [US1] Write `R/st-dstar-rerun.md`: inputs with commits, method, results (a)-(d) of FR-003, verdict lines `lemma: PASS|FAIL`, `G1 bound 0.046: PASS|FAIL`, `literal 0.005 per scenario: PASS|FAIL (k/120)`, independence statement, sha256 of script and output, line "RT review: to be done by a non-writer reviewer"
- [ ] T007 [US1] RT review of the ST re-run recorded in `R/st-dstar-rerun.md` [blocked: needs an RT reviewer who did not write the re-run]

## Phase 4: User Story 2 - five-item closure table (P2)

Goal: one table, 5 items. Independent test: quickstart.md step 7.

- [X] T008 [US2] Write `R/b1-closure.md` with the contract header, 5 rows, counts line; item 2 = ST output path + sha256, status per T006 verdicts; items 1, 3, 4, 5 OPEN with missing piece (MG-1152 receipt + RT; MG-1147 G6 mock + RT; H1 value from RP-190 lock; RP-191 record commit)
- [ ] T009 [US2] Fill item 1 (G1 counts per arm, denominator/domain and price receipt timestamps, RT verdict) in `R/b1-closure.md` [blocked: MG-1152 receipt; F0b-4 price receipt; RT reviewer]
- [ ] T010 [US2] Fill item 3 (16/16 windows, same C both arms, zero sends) in `R/b1-closure.md` [blocked: MG-1147 receipt; RT reviewer]
- [ ] T011 [US2] Fill item 4 (H1 sha256, 0 OWED cells, before price receipt) in `R/b1-closure.md` [blocked: RP-190 H1 lock, RP-196 PASS]
- [ ] T012 [US2] Fill item 5 (RP-191 record sha256, floor 14:58 EST, commit before F0b-4) in `R/b1-closure.md` [blocked: RP-191 record committed; F0b-4 receipt timestamp]

## Phase 5: User Story 3 - handoffs (P3)

- [X] T013 [P] [US3] Write `specs/rp-201-b1-study-method-closure/handoff-engineering.md`: MG-1152 (both-arm F0b-4 receipt fields: per-arm stops of 40, path spec, denominator and domain commits, price receipt time, zero sends) and MG-1147 (G6 mock: same C both arms, 16/16 windows, zero sends)
- [X] T014 [P] [US3] Write `specs/rp-201-b1-study-method-closure/handoff-rp190.md` with the ST finding on the 0.005 literal (rows over, SE, z) and the proposed corrected literal (research.md R5) [only if T006 verdict on the literal is FAIL; otherwise a one-line note that no change is needed]

## Phase 6: Polish

- [X] T015 Run quickstart.md steps 1-7 and record results in `specs/rp-201-b1-study-method-closure/status.md`, including FR-009 (inputs read; no cells file, MidiGenesis-out, rulings, RC1 result, holdout path) and SC-005 (scope of changed files)

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T006 -> T008 -> T015; T013, T014 after T006. T007, T009-T012 blocked as named.

## Parallel examples

T013 and T014 touch different files.

## Implementation strategy

MVP = US1 (item 2 evidence). US2 records the closure state; US3 tells the owners of the blocked items exactly what to
deliver.

## Phase 7: Convergence

- [X] T016 Align the dependency wording in plan.md (Technical Context) and quickstart.md step 5 with the script's actual standard-library imports (hashlib, math, os; Phi via math.erf, no statistics module) per plan: dependency decision (contradicts)
