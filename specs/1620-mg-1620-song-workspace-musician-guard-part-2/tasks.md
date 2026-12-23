# Tasks: MG-1620 an oversized view is refused and the song is still saved

**CTest regex**: `^backlog\.cap_0225\.ac02_oversized_preference_refused_song_saved$`
**Area regex**: `^(backlog\.cap_0225|core\.shell_view_session)`

**Planted faults** (local, reverted before any commit; each must make the test fail):
- `planted-save-fails` (ledger fail text): make `setViewPreference` leave its write open / mark the store failed after a refusal so the
  next song commit is refused -> version 2 not stored.
- `planted-silent-drop`: `viewNotSavedMessage` returns an empty string -> message check fails.
- `planted-trim`: `encodeViewSession` drops hidden tracks beyond 256 instead of refusing -> too_large not raised.
- `planted-exclusive-limit`: value check `>= 4096` -> the 4096-byte view is refused.

## Phase 1: Setup

- [ ] T001 Merge main into the slot branch; build Release with the build token

## Phase 2: User Story 1 - A view that is too large never costs the song (P1)

**Independent test**: song change saved, oversized views refused with the message, second song change saved, earlier view kept.

- [ ] T002 [US1] include/midigenesis/shell/view_session.h + src/shell/view_session.cpp: add `std::string viewNotSavedMessage(std::string_view code)`
  returning "The view of this song was not saved (<code>); the song itself is not affected." (contracts/view-refusal.md)
- [ ] T003 [US1] Create tests/core_standalone/view_oversize_check.cpp (header "MG-1620 backlog.cap_0225.ac02_oversized_preference_refused_song_saved";
  store and service set-up as in tests/core_standalone/shell_view_session_check.cpp): create a workspace song, commit version 1 (one note),
  save view V1 under `viewScopeForBranch(main)` / `kViewSessionKey`; record head, history length and event count; (a) a ViewSession with
  257 hidden tracks: `encodeViewSession` fails "shell.view.too_large"; (b) a 4097-byte value: `setViewPreference` fails
  "ws.service.view_value"; both `viewNotSavedMessage(code)` contain "view" and "the song itself is not affected"; head, history length and
  event count unchanged; the view reads back as V1; (c) commit version 2: ok, history length +1, the note is in the head score; (d) a
  4096-byte value is accepted; print `view_oversize_check: OK`
- [ ] T004 [US1] tests/shell.cmake after line 125: comment "# MG-1620 (CAP-0225 AC-2)", `mg_test_program(mg_core_tests view_oversize_check
  core_standalone/view_oversize_check.cpp)`, `target_link_libraries(view_oversize_check PRIVATE mg_core)`, `mg_apply_flags(view_oversize_check)`,
  `add_test(NAME backlog.cap_0225.ac02_oversized_preference_refused_song_saved COMMAND mg_core_tests view_oversize_check)`,
  `set_tests_properties(... PROPERTIES TIMEOUT 300 PASS_REGULAR_EXPRESSION "view_oversize_check: OK")`; add a row to
  tests/governance/gate_core_step/core-step-dropped-tests.tsv only if the gate's core filter drops it

## Phase 3: Split for the studio window slot (not built here)

- [ ] T005 [US1] (split) src/gui/studio_shell.cpp `saveViewSession` (2429-2430): on encode failure set `viewMessage_` from
  `shell::viewNotSavedMessage(code)` and show it once per oversized view text (remember the last refused encoding); use the same function at
  2437-2440

## Phase 4: Polish

- [ ] T006 Run the CTest regex and the area regex through the test token; apply each planted fault, confirm failure, revert
- [ ] T007 Report

## Dependencies

T001 -> T002 -> T003 -> T004 -> T006 -> T007. T005 waits on T002 and belongs to the studio window slot.

## Strategy

MVP is T002-T004 (about 1 h). Qt-free; nothing stored beyond today's view row; offline; no provider, spend or metric rows.
