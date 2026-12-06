# Tasks: E35 schema fuzz rejection census (MG-794, R6-119)

**Input**: spec.md, plan.md, data-model.md, contracts/e35-census.md

## Phase 1: Setup

- [X] T001 Freeze check: E35 entry sha256 `225a9449…09aa6d54` in scripts/experiments/frozen.json; registry entry (feature MG-794, runner E35) in scripts/experiments/evidence_registry.json

## Phase 2: User Story 1 - False-accept census on both tool paths (P1)

Independent test: `research.r6_e35` (simulated studio CLI with planted fuzz reports, bounded dry run).

- [X] T002 [US1] Write research.r6_e35 test-first in tests/r6/e35/test_e35.py: planted audit and fuzz reports (two tools, both paths, `song.notes`/`song_notes` and `#2` spellings); clean report -> support, rate 0, Wilson upper bound and rule of three 3/n; extra-field false pass -> contrary naming the counterexample; other-class false pass -> contrary; crash (exit 3221225477, no envelope) -> contrary and excluded; timeout -> not_estimable; audited tool missing on one path -> not_estimable with coverage row; exit 2 -> not_estimable; no process/socket import; bounded dry run of the real entry (PER_TOOL 200 -> 2; skip line plus OK line without midigenesis_ws.exe); register in tests/r6/experiments.cmake, honesty-reasons.json and the no_python_tooling allow-list
- [X] T003 [US1] Implement scripts/experiments/e35/analysis.py: audit census, one fuzz call, name normalisation (`n.split('#')[0].replace('_', '.')`), totals, Wilson 95% via stats.wilson, rule of three, verdict per FR-005, coverage.json, DEVIATIONS (oracle language, typed errors, MG-199 baseline)

## Phase 3: User Story 2 - Per-class, per-path and false-reject tables (P2)

- [X] T004 [US2] Extend tests/r6/e35/test_e35.py: per class x path rows with Wilson intervals; a class with no units has null rate and note `no units`; false-reject rate on oracle-valid; a planted path disagreement (equal generated and oracle_valid, different accepted) is listed; typed_errors and mg199_baseline `not_estimable`
- [X] T005 [US2] Implement the tables in scripts/experiments/e35/analysis.py (per-class.json, counterexamples.json, path disagreements, classes missing per path)

## Phase 4: Polish

- [X] T006 Add the E35 row to scripts/experiments/README.md
- [ ] T007 Run `ctest -R "^research\.r6_e35$"` through the build token; fix until green
- [ ] T008 Test-count check `ctest -N -R "^(research\.r6_e35)$"` gives 1; full Release ctest after merging main
- [ ] T009 Evidence of the dev test run under .autonomy/evidence/MG-794/ (command, exit code, log sha256, revision; local only)
- [ ] T010 RUN OF RECORD (open until MG-769; outside ctest): `python -I scripts/experiments/run_experiment.py E35 --bin-root <main>/out/r6-evidence/<commit>` from a clean tree; result.md, per-class.json, counterexamples.json, coverage.json, deviations.md, manifest under docs/lab/engineering/rounds/round6/results/E-35/

## Dependencies

T001 first; T002 before T003; T004 before T005; T003 before T005 (same file); T010 waits on MG-769. MVP: Phase 2.
Parallel: T006 beside T004/T005 (different file).
