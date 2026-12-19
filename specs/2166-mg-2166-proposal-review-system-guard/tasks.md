# Tasks: Proposal guard (MG-2166)

**Input**: spec.md, plan.md, research.md, quickstart.md. Tests first (ledger test names).

## Phase 1: Setup

- [x] T001 Register the check program `proposal_guard_check` (tests/core_standalone/proposal_guard_check.cpp) in tests/core/CMakeLists.txt with the three ledger tests `backlog.cap_0532.ac01_check_semantic_conflict_dependency` (mode dependency), `backlog.cap_0532.ac02_refuse_pitch_outside_instrument_rang` (mode range), `backlog.cap_0532.ac03_refuse_proposal_duplicate_note_field` (mode duplicate), each passing on "proposal_guard_check <mode>: OK"

## Phase 2: User Story 1 - only dependency-conflicting proposals are refused (P1)

- [x] T002 [US1] Mode `dependency` in tests/core_standalone/proposal_guard_check.cpp: mergeWithReads on one base with A (Bass bar 2), B (reads Bass bar 2, writes Keys bar 2: deferred, read reason, conflictsWith A), C (Keys bar 2 write, no read of A: kept), D (Keys bar 5: kept) (FR-001, SC-001)

## Phase 3: User Story 2 - instrument range (P1)

- [x] T003 [US2] Mode `range`: bass track on program 33 (electric_bass, 28..67): add 20 refused `ingest.instrument_range` with "electric_bass", "E1..G4" and "(28..67)" in the message; add 28 and 67 accepted; modify a note's pitch to 68 refused; velocity-only change of a base note at 20 accepted; drum track and an uncatalogued program accept any pitch (FR-002, FR-003, SC-002)
- [x] T004 [US2] Range rule in `checkNotePatch` in src/orchestration/result_ingestion.cpp: added pitch and modification pitch checked against `theory::instrumentForTrack(role, program)` when source is Program and role is not Drums

## Phase 4: User Story 3 - duplicate notes in preview and apply (P1)

- [x] T005 [US3] Mode `duplicate`: add on an identical base note, two identical additions, a move onto another note -> `ingest.duplicate_note` at checkNotePatch (preview); id twice -> `ingest.duplicate`; a note object with a repeated field fails JSON parsing with `json.duplicate_key`; removed-and-re-added identical note accepted; the duplicate proposal is invalid in mergeWithReads (apply); a patch that is clean on its base but duplicates a note on a newer version is refused by the recheck rebaseCandidate runs (`checkNotePatch` on the newer version) (FR-004..FR-006, SC-003)
- [x] T006 [US3] Duplicate-note rule in `checkNotePatch` in src/orchestration/result_ingestion.cpp: after the candidate is built, per track, equal (start, pitch) pairs where one note is added or modified by the patch quarantine with a fixed message naming track, start and pitch

## Phase 5: Polish

- [x] T007 Build Release through the build token; run `^backlog\.cap_0532\.` and the orchestration/ingestion suites (result_ingestion, conflict_resolution, region instructions, parallel roles, inline correction); list any changed fixture with its reason here (SC-004)

## Dependencies

T001 -> T002/T003/T005 (tests first) -> T004/T006 -> T007. T004 and T006 touch the same function: sequential.

## Results (2026-12-19)

Built targets `mg_core_tests` and `mg_gui` (agent-ninja-release, build token). Ran `ctest -R "^backlog\.cap_0[25][0-9][0-9]b?\."` through the test pool: 32 of 32 passed, including this feature's own tests. Under the coordinator's minimal-build rule (owner, 2026-12-18: own tests only) the wider suites named above are left to the batch gate.
