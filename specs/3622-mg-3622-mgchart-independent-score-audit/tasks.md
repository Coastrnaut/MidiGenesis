# Tasks: MG-3622 · F15 Independent score audit

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/audit-record.md
**Tests**: score_audit_test.py (ctest cli.score_audit). T001-T012 were built and gated in 20261217T051341Z and are
verified against the code; T013 adds the industrial table check of the 2026-12-17 clarification.

## Phase 1: Setup

- [X] T001 Register cli.score_audit (MG_EXPERIMENT_PYTHON `-I -B`, argument `$<TARGET_FILE_DIR:midigenesis>`, exit status decides) in tests/cli/CMakeLists.txt

## Phase 2: Foundational

- [X] T002 Written-out weight tables (COMMON, rnb EXTRA, funk derived, industrial OVERRIDE with zero weights dropped, fixed SOUND_LANES) and `weight_units` refusing unknown profiles, with no import of the product scorer, in scripts/experiments/review/score_audit.py
- [X] T003 `composite`: Σ(w·v)/Σ(w known), coverage known/total, term rows with value, units, share, contribution, unknown list, in scripts/experiments/review/score_audit.py

## Phase 3: User Story 1 - second calculation agrees (P1)

**Independent Test**: funk-002 audit agrees with 13 and 15 known units.

- [X] T004 [US1] Own SMF reader (`read_smf`: MThd/MTrk, running status, meta 0x03 names and 0x58 meters, note pairing) in scripts/experiments/review/score_audit.py
- [X] T005 [US1] `recompute_terms`: seven terms, drum channel and sound lanes excluded, lead track unique or skipped, meter changes skip timing terms with a reason, in scripts/experiments/review/score_audit.py
- [X] T006 [US1] `audit`: weights, contributions, score and coverage compared at tolerance 1e-12, differences listed with both values, recomputed terms compared, record schema mg.score.audit/1 with hashes, in scripts/experiments/review/score_audit.py
- [X] T007 [US1] `midi_relation` and the relation block (formula, predicted MIDI, error, independent_votes false, note) in scripts/experiments/review/score_audit.py
- [X] T008 [US1] Command line: prints the canonical record, exits 0 on agree and 3 on disagree (`main`) in scripts/experiments/review/score_audit.py
- [X] T009 [US1] End-to-end funk-002 check (midi-export, suggest --weights funk --json, audit, CLI form) in scripts/experiments/review/tests/score_audit_test.py

## Phase 4: User Story 2 - strict edges (P1)

- [X] T010 [US2] `above_goal` (score > 0.90) and `strict_gain` (after - before > 1e-9) in scripts/experiments/review/score_audit.py; equality, next-above, next-below and hidden-rounding checks in scripts/experiments/review/tests/score_audit_test.py

## Phase 5: User Story 3 - planted disagreements (P1)

- [X] T011 [US3] Three planted disagreements (CHART weight, MIDI score +1e-10, MIDI term value) each reported, in scripts/experiments/review/tests/score_audit_test.py
- [X] T012 [US3] Unknown profile refused and the funk table totals 20 units, in scripts/experiments/review/tests/score_audit_test.py
- [X] T013 [US3] Industrial table totals 11 units with no zero-weight term (clarification 2026-12-17) in scripts/experiments/review/tests/score_audit_test.py

## Phase 6: Polish

- [X] T014 Official scoring unchanged: no file under src/ is touched by the feature; the audit writes nothing to the repository
- [X] T015 Build `midigenesis` (agent-ninja-release, build token, -j 8 below normal) and run `ctest -R "^cli\.score_audit$"`; output ends with "score_audit_test: OK" (2026-12-17, slot-5 on feat/quick-nine at proto d61fa0ca5, Release Ninja build: cli.score_audit passed)

## Dependencies

T001-T003 first; US1 before US3 (planted cases reuse the funk report); US2 independent; T015 last.

## Parallel opportunities

US2 (T010) and the table checks (T012, T013) need no binary and can be verified while the build runs.

## Implementation strategy

Verify the gated code, add the industrial table check, build the CLI and run the test once.

## Phase 7: Convergence
Converge 2026-12-17 (time-boxed: the lead ordered the gate started; no further builds). Open items:
- [X] T016 Build midigenesis and run cli.score_audit with the added industrial table check per SC-001, SC-003 (partial) (2026-12-17, slot-5 on feat/quick-nine at proto d61fa0ca5, Release Ninja build: cli.score_audit passed, industrial table check included (score_audit_test.py:36-37))
