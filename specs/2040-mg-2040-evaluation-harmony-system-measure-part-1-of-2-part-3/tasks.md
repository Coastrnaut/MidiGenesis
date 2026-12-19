# Tasks: Brief key scored against the key heard in the notes (MG-2040)

**Input**: plan.md, spec.md, research.md, data-model.md, contracts/key-item.md
**Tests**: requested by the ledger acceptance (adherence.requested_vs_estimated_key).

## Phase 1: Setup

- [x] T001 Register the Qt-free check `adherence.requested_vs_estimated_key` (program requested_key_check, PASS_REGULAR_EXPRESSION "requested_key_check: OK") in tests/adherence.cmake

## Phase 2: Foundational

(none: the shared verdict keyVerdictNotesOnly already exists)

## Phase 3: User Story 1 - A wrong key fails even when the label says otherwise (P1)

**Independent test**: declared D minor, notes E major, D minor brief -> key item not satisfied.

- [x] T002 [US1] Write the planted cases (declared = request with notes elsewhere fails; declared other key with notes in the request passes; declared = notes passes; actual text estimated first, declared "not used") in tests/core_standalone/requested_key_check.cpp
- [x] T003 [US1] Decide the key item from keyVerdictNotesOnly (status "met" only) and write the contract text in src/analysis/analysis.cpp (promptAdherence)
- [x] T004 [US1] Reword the `evaluate.adherence` description and the `brief.key` field description ("compared with the key estimated from the notes") in src/mcp/tools/evaluation_tools.cpp

## Phase 4: User Story 2 - No estimate, no pass (P2)

**Independent test**: drum-only song declared D minor fails the D minor key item with "cannot be estimated".

- [x] T005 [US2] Add the not-estimable (drums) and ambiguous (tie) cases to tests/core_standalone/requested_key_check.cpp
- [x] T006 [US2] Not-estimable and ambiguous texts per contracts/key-item.md in src/analysis/analysis.cpp

## Phase 5: Polish

- [x] T007 Update expectations that encoded the declared-key verdict in tests/core_standalone/key_not_estimable_check.cpp (declared D minor drum song is no longer satisfied; wording "(estimated from the notes")
- [x] T008 [P] Check and, if needed, update tests/unit/test_structure_adherence.cpp, tests/unit/test_analysis.cpp and tests/core_standalone/brief_adherence_check.cpp
- [x] T009 Build mg_core_tests and the touched test targets; run the quickstart regex

## Dependencies

T001 -> T002 -> T003 -> T004; T005 -> T006 (after T003); T007, T008 after T006; T009 last.

## Parallel opportunities

T004 and T008 touch different files from T003 and can run beside it.

## Implementation strategy

MVP is User Story 1 (T001-T004); US2 closes the declared-key fallback.
