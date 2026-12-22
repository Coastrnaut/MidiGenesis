# Tasks: MG-2213 Lock warning on tempo or key edits

**Input**: specs/2213-mg-2213-rs-012-residual-no-lock-warning-on-tempo-or-key-edits-in-src/ (plan, spec, data-model, contracts/lock-warning.md)
**Tests**: requested (core oracle and the ledger-named studio test).

## Phase 1: Setup

- [ ] T001 Declare `LockWarningItem` (kind "section" | "region" | "track", name, reason, firstBar, lastBar 1-based, tempo, metre, key, fromBar) and `LockWarning` (items, text, malformed) and `tempoKeyLockWarning(before, after)` in include/midigenesis/orchestration/lock_check.h
- [ ] T002 Register `tempo_key_lock_warning_check` and CTest `core.tempo_key_lock_warning` (PASS "tempo_key_lock_warning_check: OK") in tests/regen_scope.cmake

## Phase 2: Foundational

- [ ] T003 Implement `tempoKeyLockWarning` in src/orchestration/lock_check.cpp: locked sections (song order), region locks via regionLocksOf (id order; malformed adds one line), locked tracks with notes (first note start to last note end); per range the change points (lock start, tempo, metre and key changes of both songs inside) through `timingAt`; text per contracts/lock-warning.md

## Phase 3: User Story 1 - key change over a locked section (P1) MVP

- [ ] T004 [US1] Core test: locked "Chorus" bars 9-16, key change at bar 5 lists it with key from bar 9; key change at bar 17 lists nothing; taken back before bar 9 lists nothing, in tests/core_standalone/tempo_key_lock_warning_check.cpp
- [ ] T005 [US1] Add `LockWarningConfirm` and `setLockWarningConfirm` to src/gui/document.h and ask it in `StudioDocument::apply` (src/gui/document.cpp) after the operation succeeded and before any commit; false returns `doc.lock_warning.cancelled` with nothing changed
- [ ] T006 [US1] Install the message box (title "Locked material affected", object name `lockWarningBox`, buttons "Change &anyway" and Cancel, Cancel default and escape) in src/gui/mainwindow.cpp
- [ ] T007 [US1] Studio test slots: key change through the harmony lane commit over a locked section with a confirmation answering Cancel (warning text names "Chorus"; song JSON, canUndo and dirty unchanged) and answering Change anyway (committed, one undo step), in tests/gui/test_tempo_key_lock_warning.cpp

## Phase 4: User Story 2 - tempo change over a region lock and a locked track (P1)

- [ ] T008 [US2] Core test: region lock rl1 bars 4-6 reason "approved riff" and locked Bass: tempo change at bar 3 lists both with tempo; tempo change after the last locked bar lists nothing; metre change inside counts as metre; unreadable locks named; empty locked track not listed; order sections, regions, tracks, in tests/core_standalone/tempo_key_lock_warning_check.cpp
- [ ] T009 [US2] Studio test slot: tempo change through `StudioDocument::apply` lists the region lock and the Bass track; Cancel leaves everything unchanged, in tests/gui/test_tempo_key_lock_warning.cpp

## Phase 5: User Story 3 - no prompt when nothing locked is affected (P2)

- [ ] T010 [US3] Studio test slots: note edit and a song without locks never call the confirmation; a document without a confirmation commits a lock-reaching tempo change as before; planted fault: a document whose confirmation is bypassed would commit, so the counted calls must be 1 for the reaching change, in tests/gui/test_tempo_key_lock_warning.cpp
- [ ] T011 [US3] Register the ledger alias `backlog.cap_0572.ac01_warn_tempo_key_edit_over_locks` running `mg_studio_tests test_tempo_key_lock_warning` offscreen in tests/qt/CMakeLists.txt

## Phase 6: Polish

- [ ] T012 Re-configure, build mg_core_tests and mg_studio_tests through the token, run `^(core\.tempo_key_lock_warning|test_tempo_key_lock_warning|test_harmony_lane_panel|backlog\.cap_0572\..*)$` and `^governance\.(interface_index|r6_test_honesty)$`; add a test-honesty entry if the new alias needs one (tests/r6/end_user_paths/honesty-reasons.json)

## Dependencies

T001 -> T003 -> T004/T008 ; T005 -> T006, T007, T009, T010 ; T002, T011 before runs ; T012 last.

## Parallel

The core test (T004, T008) and the studio hook (T005, T006) touch different files.
