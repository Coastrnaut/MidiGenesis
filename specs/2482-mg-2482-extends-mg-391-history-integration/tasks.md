# Tasks: History keeps a rejected alternate available, and shows the same history after a refresh (extends MG-391)

**Input**: Design documents from `specs/2482-mg-2482-extends-mg-391-history-integration/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/history-views.md, quickstart.md
**Tests**: requested by the spec (the feature is the two acceptance tests).

## Phase 1: Setup

- [ ] T001 Create the test program skeleton with the `mg2482_history_alternate` main, temp folder and case dispatch (ac01, ac02) in tests/workspace_qt/mg2482_history_alternate.cpp
- [ ] T002 Register `mg2482_history_alternate` in mg_qt_tests and `backlog.r8_209.ac01/ac02` (PASS_REGULAR_EXPRESSION "mg2482_history_alternate <case>: OK", TIMEOUT 300, offscreen) after the MG-2784 block in tests/qt/CMakeLists.txt

## Phase 2: Foundational

- [ ] T003 Add song helpers (locked first note, edits, alternative branch, merge keeping current, restore, names), a reopen helper and the HistoryView capture (manifest JSON text, heads, names, diffs, 3 searches as ordered sequences per contracts/history-views.md) in tests/workspace_qt/mg2482_history_alternate.cpp

## Phase 3: User Story 1 - A rejected alternate stays available (P1)

**Goal**: FR-001..FR-004. **Independent test**: `backlog.r8_209.ac01`.

- [ ] T004 [US1] ac01: save an alternate, reject it with a reason, capture its AlternateProbe (loads, hash equals the saved hash, rejected, rationale, diff vs main) in tests/workspace_qt/mg2482_history_alternate.cpp
- [ ] T005 [US1] ac01: reopen; later main edits, undo and redo; reopen again; the probe is unchanged at every step; reinstate then reject again keeps both records and the latest mark in tests/workspace_qt/mg2482_history_alternate.cpp
- [ ] T006 [US1] ac01: export and import; in the imported song the probe (fingerprint, mark, diff vs its base) is equal and reinstatement works there in tests/workspace_qt/mg2482_history_alternate.cpp
- [ ] T007 [US1] ac01: cleanup with a wrong code and without preview removes nothing; preview then confirm removes only the alternate, records the cleanup and leaves every other version loadable in tests/workspace_qt/mg2482_history_alternate.cpp

## Phase 4: User Story 2 - The history looks the same after a refresh (P2)

**Goal**: FR-005..FR-007. **Independent test**: `backlog.r8_209.ac02`.

- [ ] T008 [US2] ac02: build the history (branches, names, rejection, merge, restore), capture HistoryView, reopen, compare exactly in tests/workspace_qt/mg2482_history_alternate.cpp
- [ ] T009 [US2] ac02: keep an index built before an edit, save the edit, extend it and compare with a fresh build; the new version appears in the description, a search and the diff with the previous head in tests/workspace_qt/mg2482_history_alternate.cpp
- [ ] T010 [US2] ac02: a stale approval and a locked-note edit after the reopen are refused (ws.service.stale, ws.service.locked) and HistoryView is unchanged in tests/workspace_qt/mg2482_history_alternate.cpp

## Phase 5: Polish & Cross-Cutting

- [ ] T011 Build mg_qt_tests through the build token and run `r8_209|test_history_integration|candidate_rejection` through the test token; both cases print OK
- [ ] T012 Planted controls (plan.md): (a) disposition fold ignores records in src/orchestration/candidates/candidate_rejection.cpp → ac01 fails; (b) HistoryIndex::extend skips new versions in src/workspace/history_search.cpp → ac02 fails; revert both
- [ ] T013 Run `mg_repo_check test-honesty` and the interface index check (no new interface expected); remove RESUME.md

## Dependencies

T001-T003 before both stories; US1 and US2 share one file, so they run in order; T011-T013 last.

## Parallel Example

None inside the one test file; T012 (a) and (b) are independent.

## Implementation Strategy

MVP is US1 (ac01). Then US2, then the polish phase.
