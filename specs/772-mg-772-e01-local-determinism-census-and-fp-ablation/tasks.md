# Tasks: E01 local determinism census and /fp ablation (MG-772, R6-022)

**Input**: spec.md, plan.md, data-model.md, contracts/e01-census.md

## Phase 1: Setup

- [X] T001 Freeze check: E01 entry sha256 `206e81e7…edba` present in scripts/experiments/frozen.json and the registry entry (feature MG-772, runner E01) in scripts/experiments/evidence_registry.json

## Phase 2: Foundational

- [X] T002 [P] Add the stdlib SMF reader scripts/experiments/smf.py (events per track with absolute ticks, notes, tempo and metre maps, `first_difference(a, b)` -> track, track name, event index, tick, both events)
- [X] T003 [P] Add optional `env` and `cwd` keyword arguments to Context.studio in scripts/experiments/run_experiment.py (merged over the Qt path environment; recorded in the attempt line as `perturbation` names only, never values with paths)

## Phase 3: User Story 1 - census of byte identity across arms (P1)

**Independent test**: `research.r6_e01`

- [X] T004 [US1] Write research.r6_e01 test-first in tests/r6/e01/test_e01.py: simulated studio CLI (all identical -> support with identity 1.0; planted release vs core-release mismatch -> contrary naming track and first differing event; planted repeat mismatch -> contrary; fp-fast-only mismatch -> support with the ablation listed; missing snapshot in the catalog -> not_estimable; crash -> excluded, listed, not_estimable; hash tables written per configuration; no p, no interval; no process/socket import) and a bounded dry run of the real entry on a planted root with the slot binaries (skip line plus OK line when midigenesis_ws.exe is absent); register in tests/r6/experiments.cmake, add tests/r6/e01/ to the governance Python allow-list and test_e01.py to tests/r6/end_user_paths/honesty-reasons.json
- [X] T005 [US1] Implement scripts/experiments/e01/analysis.py (catalog check, units, four arms, snapshot realisation, metric identity, mismatch classification, hash tables labelled with configuration and compiler full version per FR-010, outcome and coverage)
- [X] T006 [US1] Run `ctest -R "^research\.r6_e01$"` through the build token; fix until green

## Phase 4: User Story 2 - RT-C20-1 environment perturbations (P2)

- [X] T007 [US2] Extend tests/r6/e01/test_e01.py: no perturbation change -> RT-C20-1 not upheld with the realisation count; a planted perturbation change -> upheld naming unit and perturbation
- [X] T008 [US2] Implement the five perturbations (cwd, env, locale, threads, space_path) in scripts/experiments/e01/analysis.py

## Phase 5: Polish

- [X] T009 Add the E01 row and smf.py to scripts/experiments/README.md
- [ ] T010 Test-count check `ctest --preset windows-msvc-release -N -R "^(research\.r6_e01)$"` gives 1; full Release ctest after merging main (count check done: 1 test; full Release ctest pending the final merge of main)
- [X] T011 Evidence of the dev test run under .autonomy/evidence/MG-772/ (command, exit code, log sha256, revision; local only)
- [ ] T012 RUN OF RECORD (open until MG-769): `python -I scripts/experiments/run_experiment.py E01 --bin-root <main>/out/r6-evidence/<commit>` from a clean tree; result.md, hashes-*.tsv, mismatches.json, manifest under docs/lab/engineering/rounds/round6/results/E-01/

## Dependencies

T001 first; T002, T003 before T005; T004 before T005 (test-first); T007 before T008; T012 waits on MG-769 (R6-230).
MVP: Phase 3.
