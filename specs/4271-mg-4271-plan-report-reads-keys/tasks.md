# Tasks: The report on brief and plan compares keys (MG-4271)

**Input**: spec.md, plan.md, research.md, data-model.md, quickstart.md in specs/4271-mg-4271-plan-report-reads-keys/
**Tests**: requested by the spec (FR-007): one check program, three modes.

## Phase 1: Setup

- [x] T001 Create tests/core_standalone/mg4271_plan_report_keys_check.cpp with the inline synthetic plan (one KEY line replaced per pair) and a mode switch ac01|ac02|ac03, printing `mg4271_plan_report_keys_check <mode>: OK`
- [x] T002 Register it in tests/ai_song_flow.cmake beside plan_edit_check (mg_core_tests, linked to mg_core) as `backlog.mg_4271.ac01`, `ac02`, `ac03` with PASS_REGULAR_EXPRESSION on the OK line

## Phase 2: User Story 1 - The same key written another way is kept (P1)

- [x] T003 [US1] Mode ac01 in tests/core_standalone/mg4271_plan_report_keys_check.cpp: the key row of `planTranslation` is "kept" for "E"/E_MAJOR, "F#m"/F#_MINOR, "B-flat"/Bb_MAJOR and "A#"/Bb_MAJOR, and `planTranslationText` does not name the key (FR-001, FR-003, SC-001)
- [x] T004 (decision 494: planted run not made) [US1] Write the plant C:/GIT/MidiGenesis-tmp/w-2715/plant-4271-words-compare.diff (src/orchestration/plan_report.cpp: the key result is left to the words comparison) and record that it turns `backlog.mg_4271.ac01` red (FR-007, SC-002)

## Phase 3: User Story 2 - A different key is still changed (P1)

- [x] T005 [US2] Mode ac02 in tests/core_standalone/mg4271_plan_report_keys_check.cpp: the key row is "changed" for "E"/E_MINOR and "D minor"/F_MAJOR, and `planTranslationText` names the key; a brief "E and dark" against E_MAJOR is compared as words ("changed") (FR-002, FR-003, FR-004)

## Phase 4: User Story 3 - Stored reports stay as written (P2)

- [x] T006 [US3] Mode ac03 in tests/core_standalone/mg4271_plan_report_keys_check.cpp: a stored list whose key row says "changed" for "E" and "E major" is read by `planTranslationFromJson` as "changed" and `planTranslationJson` dumps its bytes unchanged; the report made today for "E major"/E_MAJOR dumps the same bytes as the hand-written pre-MG-3986 list (FR-005, FR-006, SC-003)

## Phase 5: Polish

- [x] T007 Build `mg_core_tests` with the build token (-j 5, named target) and run `^backlog\.mg_4271\.|^ai\.plan_edit_|^core\.plan_editing$|^ai\.brief_key_text$` with the test token; logs in C:/GIT/MidiGenesis-tmp/w-2715/ (SC-004)

## Dependencies

T001 and T002 first; T003, T005 and T006 are one file and run in order; T004 after T003; T007 last.

## Implementation Strategy

US1 alone (T001-T004) is the useful first step: it proves the fault stays fixed. US2 and US3 guard the rest.
