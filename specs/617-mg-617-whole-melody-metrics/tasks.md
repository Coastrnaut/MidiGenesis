# Tasks: Whole-melody metrics (MG-617)

**Input**: specs/617-mg-617-whole-melody-metrics/ (spec.md, plan.md, research.md, data-model.md, contracts/, quickstart.md)
**Tests**: required (test-first; red-phase log before implementation).

## Phase 1: Setup

- [X] T001 Build the slot (Release) and record the source revision in .autonomy/evidence/MG-617/revision.txt
- [X] T002 Compile the eight docs/lab/songs2/*.mgl plans (seed 1) into the scratchpad and run `python -I docs/lab/songs2/melody.py` read-only plus pre-change `midigenesis analyze`; save .autonomy/evidence/MG-617/reference-before.txt

## Phase 2: Foundational (tests first)

- [X] T003 [P] Write failing analysis tests (two-lead merge vs hand-computed lab formula; chorus edit changes metrics; no-lead theme tracks; no-lead fallback note; no-melody unknown; melodySource API) in tests/unit/test_analysis.cpp
- [X] T004 [P] Write failing MGL tests (parse/format/JSON round trip of `IN CHORUS { THEME X }`, unknown theme error, duplicate THEME, compile tiles override theme with motif tag, ENGINE track + override THEME, ENGINE+THEME override note, retile uses override theme) in tests/unit/test_mgl_compiler.cpp and tests/unit/test_mgl_parser*.cpp
- [X] T005 Write a failing Qt-free core check for the override and merged melody in tests/core_standalone/mgl_check.cpp
- [X] T006 Build and run the new tests, save the failing output to .autonomy/evidence/MG-617/red-phase.log

## Phase 3: User Story 1 - The whole melody is scored (P1)

Goal: merged melody line (FR-001, FR-006, SC-001, SC-002). Independent test: T003 merge and chorus-edit cases.

- [X] T007 [US1] Add `MelodySource`, `melodySource`, `melodyNotes`, `melodySourceKindName` to include/midigenesis/analysis/analysis.h and implement in src/analysis/metric_interval.cpp (Lead tracks merged, top note per onset)
- [X] T008 [US1] Make `melodyLine` in src/analysis/analysis.cpp and `detail::melodyLineOf` delegate to `melodyNotes`; update src/analysis/metric_families.h comment

## Phase 4: User Story 2 - The analysis says which melody it scored (P1)

Goal: FR-002..FR-005. Independent test: T003 no-lead cases.

- [X] T009 [US2] Theme-track and fallback rules with notes containing "no Lead-role track" in src/analysis/metric_interval.cpp
- [X] T010 [US2] Append the ` [melody: ...]` suffix to baseline melody explanations and use "no melody track" as the unknown reason in src/analysis/analysis.cpp
- [X] T011 [US2] Add `melodySource` to `analyze` JSON in src/cli/main.cpp
- [X] T012 [US2] Update melody formula/scope text in src/analysis/metric_registry.cpp and src/analysis/metric_interval.cpp (kLine); regenerate docs/metrics with `metric_tool write-docs`

## Phase 5: User Story 3 - One track carries verse and chorus themes (P2)

Goal: FR-007..FR-010. Independent test: T004.

- [X] T013 [US3] `SectionOverride::theme` in include/midigenesis/mgl/ast.h; THEME in override items in src/mgl/parser.cpp
- [X] T014 [P] [US3] Formatter (order ENGINE, THEME, DENSITY, PARAM, VARIATION, MUTE) in src/mgl/format.cpp
- [X] T015 [P] [US3] JSON form in src/mgl/ast_json.cpp and schema in src/mgl/schema.cpp
- [X] T016 [US3] Unknown override theme → `mgl.sem.unknown_reference` in src/mgl/semantic.cpp
- [X] T017 [US3] `ArrangementCell::theme` and engine precedence in include/midigenesis/mgl/arrangement.h and src/mgl/arrangement.cpp
- [X] T018 [US3] Compiler tiles `cell.theme`, unrealized note for ENGINE+THEME, phrase placement counts overrides in src/mgl/compiler.cpp
- [X] T019 [P] [US3] Preview uses `cell.theme` in src/mgl/preview.cpp
- [X] T020 [US3] Retiling via per-section theme in src/mgl/transaction.cpp (existing lock-checked replaceRegion)
- [X] T021 [US3] Coverage row `override.theme` in src/mgl/coverage.cpp; examples text in src/mgl/examples.cpp; regenerate docs/mgl/coverage-matrix.md, mgl-1.schema.json, model-reference.md; document in docs/mgl/README.md

## Phase 6: Polish and verification

- [X] T022 Build Release, run targeted ctest (analysis, mgl, metric, cli.mgl, docs) and save .autonomy/evidence/MG-617/green-targeted.log
- [X] T023 Build and test the Qt-free core release (`windows-msvc-core-release`), save green-core-release.log
- [X] T024 Re-run the lab comparison with the new binary, save .autonomy/evidence/MG-617/reference-compare.txt (product vs melody.py, all within 0.02 or explained)
- [X] T025 Record fixture hashes kept/changed in .autonomy/evidence/MG-617/hash-changes.md and a summary.md
- [X] T026 Merge main, rebuild, rerun targeted tests, commit scoped

## Dependencies

Setup → Foundational (T003-T006) → US1 → US2 (same files, after US1) ; US3 independent of US1/US2 (different files) → Polish.
Parallel: T003/T004; T014/T015/T019.

## Implementation Strategy

MVP = US1 (merged lead line). Then US2 reporting, then US3 grammar; verify all at the end.

## Phase 7: Convergence

- [X] T027 Add a preview test proving override THEME cells are counted as theme cells with retile changes (not engine regeneration) in tests/unit/test_mgl_preview.cpp per FR-009 (partial)
