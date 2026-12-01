# Tasks: MG-504 Preference feedback

**Input**: spec.md, plan.md, data-model.md, contracts/preference-feedback.md, research.md, quickstart.md
**Tests**: required (constitution V; red-phase log before implementation).

## Phase 1: Setup

- [X] T001 Register `core.preference_feedback` in `tests/candidate_feedback.cmake`
- [X] T002 [P] Register source S892 (Christiano et al. 2017, abstract) in `docs/research/*` and `docs/round3/research/research-review.md`; write `docs/round3/research/mg-504-preference-feedback.md`

## Phase 2: Foundational (tests first)

- [X] T003 Declare the contract in `include/midigenesis/orchestration/preference_feedback.h` with stubs in `src/orchestration/preference_feedback.cpp`
- [X] T004 Write `tests/core_standalone/preference_feedback_check.cpp`, add a preferences slot to `tests/workspace_qt/test_candidate_feedback_sqlite.cpp`, write `tests/gui/test_preference_feedback_panel.cpp` (stub panel); record the red phase in `.autonomy/evidence/MG-504/red-phase.log`

## Phase 3: User Story 1 - Record a choice (P1)

- [X] T005 [US1] Implement `recordPreference` ("reason (0..500 bytes, one line, no key-shaped text)", second != first, same task, person only, one event per choice) in `src/orchestration/preference_feedback.cpp`

## Phase 4: User Story 3 - Reset without losing music (P1)

- [X] T006 [US3] Implement `resetPreferences`, `activePreferences` and `preferenceResets` (replay; choices after the latest reset are active; orch.preference.noop when nothing is active)

## Phase 5: User Story 4 - Local only (P1)

- [X] T007 [US4] Keep the module free of any provider or network path; test that no attempt rows exist and that the task's role context holds no reason (in the core check)

## Phase 6: User Story 2 - Summary (P2)

- [X] T008 [US2] Implement `preferenceSummary` (tallies per stored candidate; `pref::fitBradleyTerry` with provenance User; text with the provisional label and "not a measure of quality")
- [X] T009 [US2] Implement the undocked `src/gui/preference_feedback_panel.{h,cpp}` (two candidate pickers, Prefer first / Prefer second / No preference, reason, list, summary, Reset with confirmation and the history notice; accessible names)

## Phase 7: Polish

- [X] T010 Capability-map rows; `python -I scripts/ux_capability_check.py`; `python -I scripts/research_check.py`
- [X] T011 Native verification (Release build; targeted ctest incl. `core.preference` MG-283 regression; core Release build and `core.preference_feedback`); evidence README; scoped commit

## Dependencies

Setup and foundational first; US1 -> US3 -> US4 -> US2 (one source file); panel after the core; polish last.

## Parallel opportunities

T002 parallel with T003/T004. Optional real validation: none.

## Implementation strategy

MVP = US1 + US3 + US4 (local, resettable choices); then the summary and the panel.

## Phase 8: Convergence

- [X] T012 Add a damaged stored choice case (unreadable choice value) to `tests/core_standalone/preference_feedback_check.cpp` expecting orch.preference.record, per Edge Cases (partial)
