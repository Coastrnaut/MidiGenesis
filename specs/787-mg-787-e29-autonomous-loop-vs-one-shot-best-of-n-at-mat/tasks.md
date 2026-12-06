# Tasks: E29 autonomous loop vs one-shot best-of-N at matched compute (MG-787, pre-build)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/e29-result.md
**Tests**: required (preamble S5): `research.r6_e29` (simulation) and `research.r6_e29_dry_run` (bounded real entry).

## Phase 1: Setup

- [x] T001 Bind the feature (`mg_ledger bind MG-787`) and create specs/787-mg-787-e29-autonomous-loop-vs-one-shot-best-of-n-at-mat/
- [x] T002 Freeze check: `python -I scripts/experiments/freeze.py --check` reports E29 with sha256 3a60bc9f...0893 unchanged
- [x] T003 Allow tests/r6/e29/ in tools/repo_check/checks/no_python_tooling.cpp (Permanent, "tests of the E29 analysis in scripts/experiments/")

## Phase 2: Foundational

- [x] T004 Register `research.r6_e29` (`test_e29.py`) and `research.r6_e29_dry_run` (`test_e29.py --dry`) in tests/r6/experiments.cmake (PASS_REGULAR_EXPRESSION `r6_e29: OK` / `r6_e29_dry_run: OK`, TIMEOUT 600); re-run `cmake --preset windows-msvc-ninja` on a committed tree

## Phase 3: User Story 1 - Primary contrast L vs O (P1)

**Independent test**: `research.r6_e29` with planted traces (L better, tie, O better, k < 5, missing command).

- [x] T005 [US1] Write tests/r6/e29/test_e29.py: a simulated studio CLI (workspace import, `auto run` per arm with planted per-evaluation checks, `auto log`, `auto curve`) and the cases of US1 AS1-AS5 (support with p < 0.05 and HL > 0; null with equal AUC and MDE stated; contrary; not_estimable "not testable on this fixture set" when k < 5; not_estimable without `auto run`); the AST check refusing socket, subprocess, urllib, http, requests, asyncio, ssl imports
- [x] T006 [US1] Implement scripts/experiments/e29/analysis.py: units (24 R6-004 songs + sidecars, runner seeds), workspace per brief x seed, arms L/S/R/G via `studio auto run --arm`, O as 12 `single` runs at seeds S..S+11, evaluation records from `studio auto log`, note-level share (`brief.key`, `chord_fit.*`), best-so-far AUC over evaluations 1-12, census k, primary (wilcoxon_signed_rank p_greater or sign_test under fallback, hodges_lehmann, MDE), outcome mapping per spec FR-005, coverage, exclusions via ctx.exclude, DEVIATIONS notes (O as single runs; `auto log` read)

## Phase 4: User Story 2 - Secondaries on the same traces (P2)

**Independent test**: planted traces give the expected stop-rule rows, case table and guard report.

- [x] T007 [US2] Extend test_e29.py: a seam check id read by L appears in `objective_seam_ids` and not in the guard report (US2 AS1); identical L and R traces on a failed-constraint case are labelled `by_construction` and kept out of McNemar (AS2); the stop-rule table has every registered rule and the rerun census counts (AS3); a crashing call is excluded and listed (AS4)
- [x] T008 [US2] Implement in analysis.py: end-of-budget rates, evaluations to first full satisfaction, L-R/L-G/L-S contrasts (raw p under each id in `secondaries`; Holm within the entry runs in R6-090), guards per arm with `objective_seam_ids`, fault counts per `fault.code`, plan-level by_construction check, stop-rule table on the 24-evaluation L traces with D minus fixed-8 non-inferiority and the 10% rerun census, the 48 failed-constraint cases (restored by round 2 = evaluation 3, restoration share per round 1..4; exact McNemar; DEVIATIONS note: cases taken from the traces, not the R6-037 scripted set); write traces.jsonl, anytime-curves.json, stop-rules.json, repair-vs-resample.json

## Phase 5: User Story 3 - Recorded-plan stratum (P3)

**Independent test**: absent sources give a `not_estimable` stratum with the primary unaffected.

- [x] T009 [US3] Extend test_e29.py: absent recorded sources -> stratum not_estimable (AS1); a planted sha256 mismatch is excluded and listed (AS2); ITT and per-protocol counts reported separately with model and date (AS3)
- [x] T010 [US3] Implement the stratum in analysis.py through the corpus.py R6-220 loader (accepted MG-286 plans, sha256-checked), L and O rates descriptive

## Phase 6: User Story 4 - Dry run and run of record (P1)

- [x] T011 [US4] Implement `--dry` in test_e29.py: run the real entry through tests/r6/runner/entry_plant.py on a planted root bounded to one brief and one seed with the slot binaries; check the manifest `mode` is dry, the result schema and an outcome word; print `skip: ...` without midigenesis_ws
- [ ] T012 [US4] Registered run of record on the R6-230 evidence build from a clean tree: `python -I scripts/experiments/run_experiment.py E29 --bin-root <main>/out/r6-evidence/<commit>`; commit docs/lab/engineering/rounds/round6/results/E-29/ (OPEN: waits for MG-769)

## Phase 7: Polish

- [x] T013 Add the E29 row to scripts/experiments/README.md
- [x] T014 Test-count check `ctest --preset agent-ninja-release -N -R "^research\.r6_e29"` = 2; run both tests and record the logs under .autonomy/evidence/MG-787/ (command, exit code, log sha256, revision)
- [x] T015 Checklist count 0 (`grep -c "\- \[ \]" checklists/*.md`); divergence note (pass needs T012 after MG-769) in plan.md

## Dependencies

T002-T004 before the stories; US1 (T005-T006) before US2 and US3 (same files); T011 after T006; T012 after MG-769.
Parallel: T003 and T013 [disjoint files]. MVP: US1 plus T011.

## Phase 8: Convergence

- [x] T016 Keep every realised song per the runner's song rule: after each L/R/G/S run and each O single run export the run's final revision with `studio export --project WS --revision REV --format mid --out DIR` and `ctx.keep_song` it as songs/<arm>/<brief>_s<seed>.mid in scripts/experiments/e29/analysis.py (export used only for listening, never in the analysis; method note in DEVIATIONS); extend tests/r6/e29/test_e29.py so the simulated CLI answers `export` and the run keeps one song per realised run per FR-009 (partial)
- [x] T017 Write `objective-seam-ids.json` (the seam ids read by L/R/G and the guard ids) beside result.json in scripts/experiments/e29/analysis.py with a DEVIATIONS method note (the runner's manifest takes no per-entry block, so the list is the run-folder file plus result.json `secondary.guards`), and test it in tests/r6/e29/test_e29.py per FR-006 (partial)
