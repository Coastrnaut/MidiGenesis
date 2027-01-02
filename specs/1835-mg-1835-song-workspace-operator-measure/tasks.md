# Tasks: Confirmed save time during audition (MG-1835)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/save-confirm-time.md
**Feature test regex**: `^backlog\.cap_0330\.ac01_` (ledger test `backlog.cap_0330.ac01_measure_confirmed_save_time_during_a`).
Reruns: `^core\.workspace_autosave_standalone$|^core\.workspace_durability_standalone$|^core\.mg2447_lost_save$`.
**Planted faults** (patches in closeout/plants-g3, not run without the owner's yes, decision 484): (a) the ledger's fault: `confirmedAt` never called after a commit (the
measure step skipped) → no confirmed time; (b) the delay measured from the newest edit instead of the oldest → 900
becomes 500; (c) `failed()` clears the previous confirmed time; (d) the writer-thread path (`finishAsync`) does not
record the time; (e) the autosave calls the transport (any change to the snapshot or event list fails).
**Shown in the window**: part of this feature (ruling 583), on its own branch until the owner's yes to the two sentences.
**Song kinds**: workspace songs; classic `.mgproj` has no save status (not covered).

## Phase 1: Setup

- [x] T001 Re-read `include/midigenesis/workspace/durability.h:56-99`, `src/workspace/autosave.cpp:70-240` (the three
  `tracker_->committed` calls at :140, :166, :232) and `src/workspace/save_resolution.cpp:30-40`; no changes.

## Phase 2: Foundational

- [x] T002 Add `std::optional<std::int64_t> confirmedAtMs, confirmDelayMs` to `SaveView` and
  `void confirmedAt(std::int64_t atMs, std::int64_t oldestEditMs)` to `SaveTracker` in
  `include/midigenesis/workspace/durability.h` / `src/workspace/durability.cpp`: "only in state Saved"; delay =
  max(0, at - oldest); `committed`, `failed`, `markPending`, `confirmedFromReadBack` leave the two fields unchanged.

## Phase 3: User Story 1 - confirmed time during an audition (P1)

- [x] T003 [US1] `EditAutosave::setClock(std::function<std::int64_t()>)` in `include/midigenesis/workspace/autosave.h`
  and `src/workspace/autosave.cpp`: keep the oldest edit time of the stored batch (`firstMs_` for `flush`, a new
  `inFlightFirstMs_` set in `takeDue`); after each of the three `tracker_->committed` calls, when a clock is set, call
  `tracker_->confirmedAt(clock(), batchFirstMs)`. Add `confirmedAtMs`, `confirmDelayMs` to `SaveBadge`, copied by
  `saveBadge`; badge text unchanged.
- [x] T004 [US1] Create `tests/core_standalone/save_confirm_time_check.cpp` (Qt-free): an in-memory workspace and
  bridge as in `workspace_autosave_check.cpp`, a simulated clock, `transport::TransportState` claimed by
  `candidate_audition` and playing; scenario 1 (edit 1000, tick 1500 → 1500/500), scenario 2 (edits 1000/1200/1400,
  stored at 1900 → 1900/900; default options, so the deadline is min(1400+500, 1000+2000) = 1900), the MG-563 case (a
  save reported failed but stored, confirmed by the stale refusal at autosave.cpp:166 → time recorded), both on the synchronous and the async (`takeDue`/`storeEdit`/`finishAsync`) path;
  transport snapshot and event count identical before and after; the same run with nothing playing gives the same times;
  prints `save_confirm_time_check: OK`.

## Phase 4: User Story 2 - no time without confirmation (P1)

- [x] T005 [US2] In the same file: storage failure (failing store) → previous time kept, state failed; refusal
  (locked track) → no new time; in-flight job not answered → no new time; pending edit after a confirmed save → time
  kept; `resolveLostSave` with `LostSaveQuery::nowMs` (add the optional field in
  `include/midigenesis/workspace/save_resolution.h`, used in `src/workspace/save_resolution.cpp`) → time = nowMs,
  delay 0, `confirmedByReadBack` true; no clock set → both fields empty throughout.
- [x] T006 Register in `tests/workspace/CMakeLists.txt`:
  `mg_test_program(mg_core_tests save_confirm_time_check core_standalone/save_confirm_time_check.cpp)`,
  `target_link_libraries(... mg_core)`, `mg_apply_flags`, `add_test(NAME
  backlog.cap_0330.ac01_measure_confirmed_save_time_during_a COMMAND mg_core_tests save_confirm_time_check)` with
  PASS_REGULAR_EXPRESSION "save_confirm_time_check: OK".

## Phase 5: Polish

- [x] T007 Build `mg_core_tests`; run the feature regex, `^core\.workspace_autosave_standalone$` and the durability and
  lost-save (MG-2447) checks.

- [x] T008 [US1] `src/gui/document.cpp`: pass the studio's clock to the autosave at all three places where one is made (song
  opened, new autosave options, switch of branch); `tests/gui/test_mg1835_save_time.cpp` stores an edit after each of them.

## Phase 6: User Story 3 - the time in the window (P1)

- [x] T009 [US3] Tests first: `tests/gui/test_mg1835_time_shown.cpp`, through the window: nothing saved yet (new song and reopened
  song), saved by itself while the song plays, a failed save after a good one and its retry, Undo, a time of its own for each
  branch, another program's version, a classic song.
- [x] T010 [US3] `StudioDocument::lastSavedAtMs()` in `src/gui/document.{h,cpp}` (FR-008 to FR-011), with what
  the workspace service itself stored on each branch (`WorkspaceService::lastStoredHere`, in memory only).
- [x] T011 [US3] `MainWindow::updateSaveBadge` in `src/gui/mainwindow.cpp`: the sentence in the tooltip and the accessible
  description; a paragraph in `docs/guides/professional.md`.

- [x] T012 [US3] After the outside converge of 2026-12-31, test first (`theAlbumLoopSaves` in `tests/gui/test_mg1835_time_shown.cpp`): the
  versions of an album run count (FR-010). `WorkspaceService::storedHereNotes`, `runAlbumOnStore`, `src/gui/album_loop_panel.cpp`,
  `src/gui/role_views_host.cpp`.

## Dependencies

T001 → T002 → T003 → T004 → T005 → T006 → T007 → T008 → T009 → T010 → T011 → T012.

## Implementation strategy

Core first (status fields, autosave clock), then the check; the window last.
