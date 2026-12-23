# Tasks: Reopen a song that is no longer in the recent list (MG-2575)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/start-screen.md

**Test regex**: `^backlog\.r8_302\.` (new) plus the rerun `^core\.shell_start_screen$`

**Start**: the ledger marks MG-2575 owner-start; implement only after the owner's start.

## Phase 1: Setup

- [ ] T001 Read include/midigenesis/shell/start_screen.h, src/shell/start_screen.cpp (`startItems` ~72) and tests/core_standalone/shell_start_screen_check.cpp:78-88 (asserts exactly three items: do not change `startItems()`)

## Phase 2: Foundational

- [ ] T002 Add `openOtherItem()` (id "open_other", label "Open another song…", mnemonic 'N', recommended false, non-empty description) and `startChoices()` (= `startItems()` + `openOtherItem()`) to start_screen.h/.cpp
- [ ] T003 Add `OpenTargetKind`, `OpenTarget` and `classifyOpenTarget(path)` (std::filesystem, reads only): directory with "workspace.sqlite" → SongWorkspace; regular file with extension ".mgproj" (ASCII case-insensitive) → ProjectFile; missing → NotFound with "No song was found at <path>."; else NotASong with "<path> is not a MidiGenesis song (no song workspace or project file)."

## Phase 3: User Story 1 - Open a forgotten song (P1)

- [ ] T004 [US1] Create tests/core_standalone/start_reopen_check.cpp with case ac01: in a temp folder make a song folder (empty file workspace.sqlite), a .MGPROJ file, an empty folder and a text file; check the four kinds and the two messages; a `RecentSongs` holding 8 other songs plus `add(songFolder)` → the song is first, 8 entries, the oldest gone; refused paths leave `encode()` unchanged; planted chooser from `startItems()` only has no "open_other" id (SC-001, FR-006)
- [ ] T005 [US1] Register `backlog.r8_302.ac01_reopen_not_recent` in tests/online_offer.cmake after `core.shell_start_screen` (~21) with PASS_REGULAR_EXPRESSION "start_reopen_check ac01: OK"

## Phase 4: User Story 2 - Playable with zero sends (P1)

- [ ] T006 [US2] Create tests/qt/start_reopen_open_check.cpp (QtTest): create a song folder through `openWorkspaceDirectory` with one track holding notes, close; assert `kDatabaseFileName` equals the core literal "workspace.sqlite"; `classifyOpenTarget` → SongWorkspace; open again through `openWorkspaceDirectory`; the head score has a track with at least one note; one note edit committed through the opened `WorkspaceService` succeeds (editable, FR-004); through a separate raw SQLite connection the request_journal and provider_audit row counts are 0; an `ActionJourney` of "choose path", "Enter" reaches composing in at most `kMaxActionsToCompose` (SC-002)
- [ ] T007 [US2] Register with `mg_add_backlog_qtest(backlog.r8_302.ac02_playable_zero_sends start_reopen_open_check qt/start_reopen_open_check.cpp)` and `target_link_libraries(start_reopen_open_check PRIVATE mg_workspace_qt Qt6::Sql)` in tests/qt/CMakeLists.txt

## Phase 5: User Story 3 - Order with fallback words (P2)

- [ ] T008 [US3] Case ac03 in start_reopen_check.cpp: `startChoices()` ids are compose_ai, compose_offline, open_recent, open_other; only the first is recommended; mnemonics A, O, R, N are distinct; `connectionStateText(OfferMode::Fallback, "Claude", false, "<announcement>")` contains the announcement word for word; `OfferMode::Connected` text does not contain it (SC-003)
- [ ] T009 [US3] Register `backlog.r8_302.ac03_order_and_fallback_words` in tests/online_offer.cmake with PASS_REGULAR_EXPRESSION "start_reopen_check ac03: OK"

## Phase 6: Polish

- [ ] T010 Re-configure (new test sources); build mg_core_tests and mg_qt_tests through the build token; run `^backlog\.r8_302\.` and `^core\.shell_start_screen$`

## Split MG-2575-gui (studio window slot, not in this feature)

- src/gui/start_screen.cpp: an "Open another song…" button from `openOtherItem()` after Open recent, a folder/file picker, `classifyOpenTarget` on the choice, the refusal message in the dialog, success through the existing open path plus `RecentSongs::add`, and the lock message for a held song.

## Dependencies

T001 → T002 → T003 → US1 (T004-T005); US2 (T006-T007) needs T003; US3 (T008-T009) needs T002 and shares start_reopen_check.cpp with US1. T006 [P] with T004 (different files).
