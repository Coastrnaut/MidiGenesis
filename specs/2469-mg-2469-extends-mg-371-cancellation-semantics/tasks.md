# Tasks: MG-2469 stale palette runs refused, late results kept and recorded after a cancel

**Input**: specs/2469-mg-2469-extends-mg-371-cancellation-semantics/ (spec, plan, data-model, contracts, quickstart)
**Tests**: requested by the ledger acceptance (backlog.r8_196.ac01..ac03).

## Phase 1: Setup

- [x] T001 Create tests/core_standalone/mg2469_cancel_late_check.cpp with a mode argument (ac01 | ac02 | ac03) printing "mg2469_cancel_late_check <mode>: OK", and register backlog.r8_196.ac01..ac03 in tests/core/CMakeLists.txt (mg_test_program, mg_core, PASS_REGULAR_EXPRESSION per mode, TIMEOUT 300)

## Phase 2: User Story 1 - stale palette list refused (P1)

**Independent test**: backlog.r8_196.ac01.

- [x] T002 [US1] Add `PaletteRunRefusal{code, reason}`, `kPaletteStaleCode = "palette.stale_revision"` and `std::optional<PaletteRunRefusal> paletteRunCheck(std::string_view builtAt, std::string_view current)` to include/midigenesis/shell/palette.h; implement in src/shell/palette.cpp: nullopt when builtAt is empty or equal; reason exactly "the song changed since this list was built (built at <A>, now <B>); the list was refreshed, choose again" with <B> "none" when current is empty
- [x] T003 [US1] In src/gui/command_palette.h/.cpp record `builtAt_` from `w_->presentation()->revision()` in `open()`; in `runSelected()` check first: on a refusal rebuild the entries (cataloguePalette), record the new revision, keep the query, re-filter, show the reason in the status line, run nothing, return false
- [x] T004 [US1] Mode ac01 in tests/core_standalone/mg2469_cancel_late_check.cpp: build at head A (workspace with a seeded song), check allows; another actor commits B, check refuses with the code and reason naming A and B; recheck at B allows; empty builtAt allows; nothing committed by the checks (head unchanged)

## Phase 3: User Story 2 - no late mutation (P1)

**Independent test**: backlog.r8_196.ac02.

- [x] T005 [US2] Mode ac02: commit a person's note edit on draft-1, capture every branch head and the draft's notes, cancel the session, store a late result for a running task (produceCandidate); every branch head and the draft notes are unchanged note for note; admit is refused with orch.cancel.cancelled and the attempt count does not grow

## Phase 4: User Story 3 - late result kept and recorded (P2)

**Independent test**: backlog.r8_196.ac03.

- [x] T006 [US3] Add `LateCandidate{task, candidateRevision, candidateHash, createdAt}` and `Result<std::vector<LateCandidate>> SessionCanceller::lateCandidates(const ws::SessionId&)` to include/midigenesis/orchestration/cancellation.h; implement in src/orchestration/cancellation.cpp: empty without a cancel record; for each task in record.cancelled (record order), listCandidates order, keep those with createdAt >= record.at; read-only
- [x] T007 [US3] Mode ac03: never-cancelled session gives an empty list; a candidate stored before the cancel (succeeded task) is not listed; after the cancel a late candidate for a cancelled task (stored at a time after the record) is listed with its task and revision; two late results for one task are both listed in store order; storing an identical late result again lists it once; reading the list leaves the attempt count and every branch head unchanged

## Phase 5: Polish

- [x] T008 Build mg2469_cancel_late_check, test_cancellation and the studio target through the build token; run `ctest -R "^(backlog\.r8_196\.|test_cancellation|test_palette)"` through the test token
- [x] T009 Planted faults (FR-007), each reverted: paletteRunCheck always nullopt -> ac01 fails; the late patch committed to draft-1 in the test -> ac02 fails; lateCandidates returns empty -> ac03 fails; record the results in the commit message
- [x] T010 Delete RESUME.md of this folder in the last commit of the id

## Dependencies

T001 -> T002 -> T004; T003 after T002; T005 after T001; T006 -> T007; T008 after T003..T007; T009 after T008.

## Parallel opportunities

T002/T006 touch different files and can be written in parallel; T003 is the only GUI task.

## Implementation strategy

MVP is US1 (T002..T004); US2 is a proof over existing behaviour; US3 adds the read-only list.
