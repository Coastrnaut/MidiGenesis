# Tasks: Candidate records (MG-3578)

Tests are written and compiled, not run (BUILD-1000); test tasks say "run deferred to the final test run".

## Phase 1: Foundational

- [X] T001 Declare CandidateDetails, CandidateApproval, CandidateRecord, recordText, recordHash and CandidateStore in include/midigenesis/generators/candidate_record.h (fields per data-model.md: "toolVersion >= 1", "parameters name → text, sorted", "added, removed: note ids, ascending")
- [X] T002 Implement recordText (fixed field order, approval left out) and recordHash (sha256Hex) and the change lists in src/generators/candidate_record.cpp

## Phase 2: User Story 1 - Know where a proposal came from (P1)

- [X] T003 [US1] Implement keep (candidate.unchanged, candidate.duplicate), find and adopt (stored as given) in src/generators/candidate_record.cpp
- [X] T004 [P] [US1] Write the keep/read-back/equal-hash cases in tests/core_standalone/candidate_record_check.cpp (written, not run; run deferred to the final test run)

## Phase 3: User Story 2 - Edit or discard (P1)

- [X] T005 [US2] Implement edit (child with the parent id, same base) and discard (candidate.approved) in src/generators/candidate_record.cpp
- [X] T006 [P] [US2] Write the edit and discard cases in tests/core_standalone/candidate_record_check.cpp (written, not run; run deferred to the final test run)

## Phase 4: User Story 3 - Apply once, undo exactly (P1)

- [X] T007 [US3] Implement approve with checks in the order unknown, altered, applied, sibling_approved, stale; and undo (exact base, candidate.stale) in src/generators/candidate_record.cpp
- [X] T008 [P] [US3] Write approve-once, second approve, sibling, stale, altered (adopted with a changed result), undo exact and undo-after-edit cases in tests/core_standalone/candidate_record_check.cpp (written, not run; run deferred to the final test run)

## Phase 5: Polish

- [X] T009 Register candidate_record_core_check and core.candidate_records in tests/generators/CMakeLists.txt
- [X] T010 Re-run the configure preset, compile `--target mg_core candidate_record_core_check` through the build token; confirm candidate_record.cpp is in the log — compiled 2026-12-14 00:21-00:22 EST (build/s6-p-b5.log: candidate_record.cpp, candidate_record_check.cpp)
- [X] T011 Code commit "MG-3578: ..." with the test name and the spec commit sha

## Dependencies

T001 → T002 → T003 → T005 → T007; test tasks beside their story; all → T009 → T010 → T011.
