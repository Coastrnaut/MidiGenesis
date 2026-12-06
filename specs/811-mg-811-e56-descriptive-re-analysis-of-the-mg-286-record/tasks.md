# Tasks: E56 descriptive re-analysis of the MG-286 recorded arms

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/e56-result.md. Tests are requested (named test `research.r6_e56`).

## Phase 1: Setup

- [X] T001 Freeze check: E56 entry sha256 `b15a0d98…fd54680` in scripts/experiments/frozen.json; registry entry (feature MG-811, runner E56) in scripts/experiments/evidence_registry.json

## Phase 2: Foundational

- [X] T002 Add `brief_targets(attrs)` (brief_targets v1 from a sidecar row: tempo_bpm, key with mode when stated, metre; stated_in_text = source text) and `key_met(realised, attrs)` (tonic pitch class, mode family, church modes by scale pitch-class set; None when no tonic is stated) to scripts/experiments/corpus.py

## Phase 3: User Story 1 - Recorded Claude arms re-described (P1)

**Independent test**: `research.r6_e56`.

- [X] T003 [US1] Write research.r6_e56 test-first in tests/r6/e56/test_e56.py: a simulated studio CLI (snapshot, adherence with realised_key and plan_vs_brief, lab critique-loop) over a synthetic 30-prompt corpus in the MG-286 cell schema read through the R6-220 loader with a planted corpus_sources.json; X8-shaped corpus (claude-direct-mgl 28 ok + 2 failed at 2026, claude-tools 30 ok) -> support, ITT/PP rates, HL row over 30 prompts; failed cells scored 0 ITT and absent PP; a sha256-mismatched plan excluded and listed; a changed accepted count -> contrary naming it; sources absent -> not_estimable with no studio call; crash -> excluded and not_estimable; refused realisation scores 0; key_met and brief_targets unit checks; no process/socket import; bounded dry run of the real entry on a planted root (two cells; skip line plus OK without midigenesis_ws.exe); register in tests/r6/experiments.cmake, honesty-reasons.json and the no_python_tooling allow-list
- [X] T004 [US1] Implement scripts/experiments/e56/analysis.py: sources check, cells, exclusions, realise + adherence per accepted cell, verdicts, prompt-level ITT and PP rates, pairing with stats.hodges_lehmann, X8 rows, outcome per FR-007, cells.json and x8.json, DEVIATIONS (loader path, reproduce/snapshot, A4 mode)

## Phase 4: User Story 2 - A4, local arms and census (P2)

- [X] T005 [US2] Extend tests/r6/e56/test_e56.py: A4 rows from critique-loop with the shared plan and cell seed, not_refinable listed; local pairing in its own table; census matching/differing/no_plan per arm; accepted rate per arm
- [X] T006 [US2] Implement A4, local pairing, census and arms.json in scripts/experiments/e56/analysis.py

## Phase 5: Polish

- [X] T007 Add the E56 row to scripts/experiments/README.md
- [X] T008 Run `ctest -R "^research\.r6_e56$"` through the build token; fix until green
- [X] T009 Test-count check `ctest -N -R "^(research\.r6_e56)$"` gives 1; full Release ctest after merging main
- [X] T010 Evidence of the dev test run under .autonomy/evidence/MG-811/ (command, exit code, log sha256, revision; local only)
- [ ] T011 RUN OF RECORD (open until MG-769; outside ctest): `python -I scripts/experiments/run_experiment.py E56 --bin-root <main>/out/r6-evidence/<commit>` from a clean tree with the recorded sources present; result.md, cells.json, arms.json, x8.json, deviations.md, manifest under docs/lab/engineering/rounds/round6/results/E-56/

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T006 -> T007..T010; T011 waits on MG-769. T007 is parallel to T005/T006.

## Implementation strategy

MVP = US1 (primary and X8 agreement); US2 adds the secondaries in the same files.
