# Tasks: E57 descriptive re-measurement, LLM plan vs parser-only route

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/e57-result.md. Tests are requested (named test `research.r6_e57`).

## Phase 1: Setup

- [X] T001 Freeze check: E57 entry sha256 `c75912ca…9751f74a0d` in scripts/experiments/frozen.json; registry entry (feature MG-812, runner E57) in scripts/experiments/evidence_registry.json; corpus.key_met and corpus.brief_targets present (MG-811)

## Phase 2: User Story 1 - Realised-key satisfaction vs P-hint (P1)

**Independent test**: `research.r6_e57`.

- [X] T002 [US1] Write research.r6_e57 test-first in tests/r6/e57/test_e57.py: a simulated studio CLI (snapshot, reproduce, adherence realised fields, lab arm with constraint_set) over a synthetic 30-prompt corpus (claude-direct-mgl, claude-tools, local arms; failed cells; one sha256 mismatch) read through the R6-220 loader with the real sidecar and tuning prompts; planted realised keys giving known b and c against P-hint; primary rates with Wilson intervals over 30 prompts; failed cells not satisfied ITT, absent PP; a P-hint parsed key differing from P-text -> contrary naming the prompt; sources absent -> not_estimable with no studio call; crash -> not_estimable; no process/socket import; bounded dry run of the real entry on a planted root (one prompt, RANDOM_PLANS bound; skip line plus OK without midigenesis_ws.exe); register in tests/r6/experiments.cmake, honesty-reasons.json and the no_python_tooling allow-list
- [X] T003 [US1] Implement scripts/experiments/e57/analysis.py: cells, exclusions, LLM realisations, stand-in runs, realised fields via adherence, judge(), comparisons (stats.wilson), primary, X8 rows, outcome per FR-007, realisations.json, comparisons.json, x8.json, DEVIATIONS

## Phase 3: User Story 2 - Secondaries, controls, miss classes (P2)

- [X] T004 [US2] Extend tests/r6/e57/test_e57.py: every LLM arm vs P-text, P-hint, A0-A3 per seed; Qwen rows only at Qwen seeds; shuffled-brief (derangement without fixed points, matched minus deranged share); random baseline (uncompilable plans dropped, kept count, per-attribute rates); key-miss classes; stand-in genre; by-construction tempo/metre rows
- [X] T005 [US2] Implement the shuffled-brief control, the random valid-plan sampler and baseline, key-miss classes, genre and controls.json in scripts/experiments/e57/analysis.py

## Phase 4: Polish

- [X] T006 Add the E57 row to scripts/experiments/README.md
- [ ] T007 Run `ctest -R "^research\.r6_e57$"` through the build token; fix until green
- [ ] T008 Test-count check `ctest -N -R "^(research\.r6_e57)$"` gives 1; full Release ctest after merging main
- [ ] T009 Evidence of the dev test run under .autonomy/evidence/MG-812/ (command, exit code, log sha256, revision; local only)
- [ ] T010 RUN OF RECORD (open until MG-769; outside ctest): `python -I scripts/experiments/run_experiment.py E57 --bin-root <main>/out/r6-evidence/<commit>` from a clean tree with the recorded sources present; result.md, realisations.json, comparisons.json, controls.json, x8.json, deviations.md, manifest under docs/lab/engineering/rounds/round6/results/E-57/

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T006..T009; T010 waits on MG-769. MG-811's corpus helpers are on this branch.

## Implementation strategy

MVP = US1 (primary and the decisive X8 row); US2 adds the secondaries in the same files.
