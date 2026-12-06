# Tasks: E64 X6b metric null control and graded perturbations on varied material (MG-818, R6-228)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/e64-check.md

## Phase 1: Setup

- [X] T001 Freeze check: E64 entry sha256 `a357893f…e926` in scripts/experiments/frozen.json; registry entry (feature MG-818, runner E64, outputs results/E-64/) already in scripts/experiments/evidence_registry.json
- [X] T002 Allow the test folder: permanent entry `tests/r6/e64/` ("tests of the E64 analysis in scripts/experiments/") in tools/repo_check/checks/no_python_tooling.cpp; `test_e64.py` in the python-checks list of tests/r6/end_user_paths/honesty-reasons.json

## Phase 2: Foundational

- [X] T003 Add `write(song) -> bytes` (format 1, the reader's events back to SMF bytes) to scripts/experiments/smf.py with a round-trip self-check in the test (read(write(read(x))) == read(x))

## Phase 3: User Story 1 - null control (P1)

- [X] T004 [US1] Write research.r6_e64 test-first in tests/r6/e64/test_e64.py: simulated studio CLI (`--help`, `analyze`, `export`) over two songs with one planted perturbation each: support with 0 null movers; a planted null mover (value change, and a known->unknown change) named with its song -> contrary with `invalid_until_fixed`; plan-text -> SMF format loss described, not counted; no `analyze`/`export` -> not_estimable; crash excluded and listed -> not_estimable; writer identity that moves a metric -> `writer_moved`, not_estimable; no p or interval; no process/socket import. Register in tests/r6/experiments.cmake (LABELS research, PASS_REGULAR_EXPRESSION "r6_e64: OK", TIMEOUT 300)
- [X] T005 [US1] Implement scripts/experiments/e64/analysis.py: catalog discovery, base values, project and SMF round trips, moved-metric comparison (value or known/unknown state), format-loss description, coverage, outcome; keep every written song (ctx.keep_song)

## Phase 4: User Story 2 - graded perturbations (P2)

- [X] T006 [US2] Extend the test: a planted monotone response gives monotone share 1 and positive Spearman; an unexpected mover is named per kind; an expected metric without change has monotone share 0; perturbations.json lists kinds, strengths, seed base and expected metrics
- [X] T007 [US2] Implement in scripts/experiments/e64/analysis.py: writer identity, the three kinds x three strengths (seed 20261203 + song number; drums keep pitches), graded secondaries via stats.spearman, unexpected movers, perturbations.json

## Phase 5: User Story 3 - not estimable and the dry run (P3)

- [X] T008 [US3] Bounded dry run of the real E64 entry on a planted root with tests/r6/runner/entry_plant.py and the slot's binaries (two songs, one perturbation cell each, by editing the planted copy of the analysis only); expects support or a named contrary result with the manifest fields, the result schema and the outcome word; skips cleanly without midigenesis_ws
- [X] T009 [US3] Build Release through the build token and run `ctest -R "^research\.r6_e64$"`, governance.r6_no_python_tooling, governance.r6_test_honesty, governance.r6_repo_check_helpers; fix until green

## Phase 6: Polish

- [X] T010 Add the E64 row to scripts/experiments/README.md and mention the writer in the smf.py row
- [ ] T011 run of record: waits on MG-769 (evidence build freeze); pass needs the frozen-build run. Run E64 on the R6-230 evidence build (through MG-786): result.md, perturbations.json, manifest, attempts.jsonl under docs/lab/engineering/rounds/round6/results/E-64/

## Dependencies

T001-T003 before T004; T004 before T005; T006 before T007; T005, T007 before T008; T011 waits on MG-769.
T002 and T003 can run in parallel (different files).

## Phase 7: Research ruling follow-up (2026-12-06, research/paper d6bacd469, docs/lab/paper/v2/deviation-log.md E64)

Appended under the lead's instruction; the ruling is binding over the earlier spec text that described every
plan-to-SMF change as format loss (spec lines on "described format loss, not counted").

- [X] T012 scripts/experiments/e64/analysis.py: format loss only on the plan-to-SMF crossing and only when the value becomes unknown or the R6-006 card (`studio metrics card --all`: definition formula, scope, unknown_when) names the chord map or the section plan; any other move on that crossing, and any move in the SMF-to-SMF or project round trip, is a violation (primary, with its crossings); every format-loss metric named with its count
- [X] T013 perturbations.json (seeds, kinds, expected metrics, the rule and the card-named input list) written in the run folder before any arm runs, its sha256 recorded in the result; per-cell records moved to cells.json. In a run of record the run folder is results/E-64/, so the file lands there (no runner change; reversible lead decision)
- [X] T014 tests/r6/e64/test_e64.py on dev fixtures only (simulated studio and a bounded dry run on main-01/02; never out/r6-holdout): card-named loss, an unnamed crossing move is a violation, no cards -> unknown only, the file frozen before the first analyze; the dry run reports its outcome instead of asserting support; `research.r6_e64` 34/34
