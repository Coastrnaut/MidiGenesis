# Tasks: Composer session status matches the real save outcome (MG-1590)

**Input**: spec.md, plan.md, research.md, quickstart.md

## Phase 1: Foundational

- [X] T001 `noteSaveOutcome(const Status&)` in src/gui/composer_session.{h,cpp}: appends " (session not saved: <code>)" on failure; `persist()` uses it on every path, the restored path included (FR-001, FR-004)

## Phase 2: User Story 1 - decisions on a restored session (P1)

- [X] T002 [US1] `approveRow`/`rejectRow` restored paths: save first, then set the status: saved -> "... The decision is saved in the song."; failed -> "..., but the decision could not be saved (<code>): it is lost when the song is reopened unless a later save succeeds. Retry the save from the save status." in src/gui/composer_session.cpp (FR-002)
- [X] T003 [US1] Offscreen test tests/gui/test_composer_save_status.cpp: run an offline session on a real song folder, restore it in a second service, hold the song database's write lock, reject: status names the code and claims no save; release the lock, reject another: "The decision is saved in the song."; registered as `backlog.cap_0215.ac01_status_text_matches_outcome` (RESOURCE_LOCK qt-offscreen) in tests/composer.cmake (SC-001, SC-002)

## Phase 3: User Story 2 - cancel and run end (P1)

- [X] T004 [US2] Idle `cancel()`: set the cancelled text, then save and append the outcome in src/gui/composer_session.cpp (FR-003)

## Phase 4: Polish

- [X] T005 Build Release; run the quickstart test and the composer session tests (`test_composer_session*`, `test_ai_song_flow`) (owner rule 2026-12-19: only the feature's own tests ran: test_composer_save_status and backlog.cap_0215.ac01_status_text_matches_outcome, both passed; wider composer tests left to the gate)

## Dependencies

T001 -> T002 -> T003; T004 after T001; T005 last.
