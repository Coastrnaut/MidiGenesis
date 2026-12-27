---
description: "Task list for MG-4175: one damaged preference entry does not block a task's preferences for good"
---

# Tasks: One damaged preference entry does not block a task's preferences for good (MG-4175)

**Input**: specs/4175-mg-4175-damaged-preference-event/ (spec.md, plan.md, research.md, data-model.md, contracts/preference-damage.md, quickstart.md)

**Tests**: required by the spec (SC-001..SC-005, the person's way with a planted fault). No build or test run now (lead
rule); the combined build runs the quickstart later.

## Phase 1: Setup

- [X] T001 List the readers of activePreferences, activeSectionPreferences, preferenceSummary and preferenceResets in src/ and confirm each keeps its output form when a damaged entry is left out (comparison_journey, listening_import, revision_request, variant_ranking, the panel)

## Phase 2: Foundational

- [X] T002 In include/midigenesis/orchestration/preference_feedback.h add `struct DamagedPreference { id; reason; }`, `PreferenceReset::retiredDamaged`, `PreferenceSummary::damaged` and `damagedPreferences(song, task)`, and update the error comments (orch.preference.record no longer returned for a damaged entry)
- [X] T003 In src/orchestration/preference_feedback.cpp make scan() collect a damaged entry (reasons: "not readable data", "not a choice record", "format <label> is not readable by this build", "unknown choice value '<v>'", at most 64 bytes of a stored value quoted) into the window list instead of failing; a reset event closes the window with `retired` and `retiredDamaged` and clears both lists; store errors still fail

## Phase 3: User Story 1 - The other choices still count (P1)

**Goal**: damaged entries are left out and named. **Independent Test**: test_mg4175_damaged_preference (first part).

- [X] T004 [US1] In src/orchestration/preference_feedback.cpp implement damagedPreferences() and fill PreferenceSummary::damaged; append " N stored choice(s) could not be read and are left out: <ids>." to the summary text only when N > 0
- [X] T005 [US1] In src/gui/preference_feedback_panel.h/.cpp refresh(): add the last list line "Left out: N stored choice(s) of this task could not be read (<ids>)." when N > 0, and keep the number of real choices in a member for the reset question
- [X] T006 [US1] Create tests/gui/test_mg4175_damaged_preference.cpp (offscreen, panel as in test_preference_feedback_panel): two readable choices, one damaged entry ("maybe") of the task and one of another task; list has 2 choice lines plus 1 line naming the damaged id and not the other task's; summary counts 2 and names the id; a new choice is counted (3). Planted fault: the present scan (list shows "Choices could not be read")

## Phase 4: User Story 2 - Reset always works (P1)

**Goal**: reset accepted with damaged entries and retires them. **Independent Test**: test_mg4175_damaged_preference (reset part).

- [X] T007 [US2] In src/orchestration/preference_feedback.cpp resetPreferences(): `orch.preference.noop` only when the window has neither readable nor damaged entries; payload `retired_damaged` only when above 0; return both counts
- [X] T008 [US2] In src/gui/preference_feedback_panel.cpp reset(): the question counts real choices and damaged entries; the status adds " and N damaged entr(y/ies)" when the reset retired any
- [X] T009 [US2] Extend tests/gui/test_mg4175_damaged_preference.cpp: confirmed reset names 3 choices and 1 damaged entry, list and summary empty after; a reset with only a damaged entry after it is accepted and the entry is no longer named; an empty window is refused as today

## Phase 5: User Story 3 - Nothing is deleted (P2)

**Goal**: the store only grows by reset records. **Independent Test**: event counts in both tests.

- [X] T010 [US3] In tests/gui/test_mg4175_damaged_preference.cpp assert the store's event count grows only by the reset records and the damaged event is still stored with its payload
- [X] T011 [P] [US3] Change the damaged step of tests/core_standalone/preference_feedback_check.cpp: the "maybe" entry is left out and named by damagedPreferences and the summary; reset is accepted and returns retiredDamaged 1; a later choice counts and the retired entry is not named; the event count grows only by the reset; a damaged entry of each kind (not JSON, not an object, another schema) is named with its reason

## Phase 6: Polish

- [X] T013 [round 2] Build mg_core_tests and the GUI test runner (new GUI test file: configure), `ctest -N` then `^(test_mg4175_damaged_preference|test_preference_feedback_panel|core\.preference_feedback|.*preference.*|.*variant_ranking.*|.*comparison_journey.*|.*listening_import.*|.*revision_request.*)$` (done: the 11 tests the regex names in the full test list passed: test_mg4175_damaged_preference, test_preference_feedback_panel, core.preference_feedback, core.preference_loop at fd41692173 (C:/GIT/MidiGenesis-tmp/batch-p-logs/r3-tests-rerun3-fd41692173.log); core.comparison_journey_standalone, core.revision_request, core.variant_ranking, test_comparison_journey_sqlite, test_preference_model, test_revision_request_panel, test_variant_ranking_panel at 04e0c32c4d (C:/GIT/MidiGenesis-tmp/batch-p-logs/r3-tests-final.log))
- [X] T012 Write the converge table (FR, SC, AC to code line and assertion) in the converge commit

## Dependencies

- T002, T003 before all later tasks; T004 before T005; T007 before T008; T006 before T009 and T010 (same file).

## Parallel Example

- T011 beside T005-T010 (different file).

## Implementation Strategy

US1 and US2 together are the MVP (both P1); US3 is assertions only.

## Phase 7: Convergence

- [X] T014 Assert the other three damage reasons ("not readable data", "not a choice record", "format <label> is not readable by this build", the 64-byte quote) in tests/core_standalone/preference_feedback_check.cpp per Edge Cases / data-model DamagedPreference (partial)
