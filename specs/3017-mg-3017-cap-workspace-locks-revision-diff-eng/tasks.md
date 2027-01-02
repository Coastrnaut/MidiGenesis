# Tasks: Locked material and requested changes in the version diff (MG-3017)

**Input**: specs/3017-mg-3017-cap-workspace-locks-revision-diff-eng/ (spec, plan, research, data-model, contracts/diff-locks.md, quickstart)

**Tests**: required (SC-001..SC-003). Feature test regex: `^backlog\.mg_3017\.`

## Phase 1: Setup

- [x] T001 (read: reads-night-2.md section 28, bd407b324b) Read src/cli/studio/studio_branch.cpp (cmdBranchDiff and its registration with the output schema), include/midigenesis/workspace/scope_check.h and include/midigenesis/workspace/merge_action.h (parseMergeBars)

## Phase 2: Foundational

- [x] T002 (log: closeout/logs-group-2/group2-green-1af310c7ef.log, backlog.mg_3017.ac02_planted_locked_change_rejected, 1af310c7ef; read: reads-night-2.md section 28) Create include/midigenesis/workspace/diff_locks.h per contracts/diff-locks.md: `LockCheck {subject, identity, state (identical|changed|removed), notesChanged, controlsChanged}`, `RequestCheck {tracks, fromBar, toBar, changedInside, tookEffect, changedOutside, outside (<=20 {track, bar}), more}`, `DiffLocks {locks, optional request}`, `checkLocksAndRequest(before, after, optional<DeclaredScope>)`, `diffLocksJson`; Qt-free
- [x] T003 Re-run `cmake --preset windows-msvc-ninja` once src/workspace/diff_locks.cpp exists (MG_CORE_MODULES glob)

## Phase 3: User Story 1 - locked parts came through untouched (P1)

**Independent test**: `backlog.mg_3017.ac01_requested_changed_locked_identical`, `backlog.mg_3017.ac02_planted_locked_change_rejected`.

- [x] T004 (log: closeout/logs-group-2/group2-green-1af310c7ef.log, backlog.mg_3017.ac02_planted_locked_change_rejected, 1af310c7ef; read: reads-night-2.md section 28) [US1] Implement the lock part in src/workspace/diff_locks.cpp: every track with `locked` in `before`: notes compared by id with all fields, controller events as multisets (`controls_changed` = the larger of the number of `before` events with no equal event left in `after` and the number of `after` events with no equal event left in `before`; one moved event counts 1); absent in `after` -> removed; locked notes on unlocked tracks by id; locked chords by start (all fields); locked sections by start bar (own fields, plus `lockedSectionNoteChanges(before, after)`); order "subject (track, note, chord, section), then identity ascending"
- [x] T005 [P] [US1] Create tests/cli/studio/reports/diff_locks_check.cpp mode `locks`: planted song with drums and bass locked, lead edited in bars 9-16; both locked tracks identical; one more pair where one drum controller event moved (same count): drums changed with controls_changed 1; print `diff_locks_check: OK locks`
- [x] T006 [US1] Also in mode `locks`: a locked chord changed, a locked section with a note changed in its bars, a locked track removed, a track unlocked in `after` but edited (still changed); assert each entry and the fixed order

## Phase 4: User Story 2 - requested change happened, and only there (P1)

**Independent test**: `backlog.mg_3017.ac03_planted_request_unchanged_rejected`.

- [x] T007 (log: closeout/logs-group-2/group2-green-1af310c7ef.log, backlog.mg_3017.ac03_planted_request_unchanged_rejected, 1af310c7ef; read: reads-night-2.md section 28) [US2] Implement the request part in src/workspace/diff_locks.cpp: the scope is `DeclaredScope{tracks, begin, end}` with begin/end from the 1-based inclusive bars on `before`'s time map ("a request with only tracks covers the whole song on those tracks, one with only bars covers every track in those bars"); inside = changed notes in scope (`changedNoteIds` minus `outOfScopeNoteIds`) plus differing controller events of requested tracks in range; took_effect = inside >= 1; outside = the rest, up to 20 named {track, bar} ascending, then `more`
- [x] T008 (log: closeout/logs-group-2/group2-green-1af310c7ef.log, backlog.mg_3017.ac03_planted_request_unchanged_rejected, 1af310c7ef; read: reads-night-2.md section 28) [US2] In src/cli/studio/studio_branch.cpp: options `--request-tracks` (comma list of track numbers) and `--request-bars FROM-TO` (parseMergeBars) in the command's input schema; a bad value or a `validateDeclaredScope` refusal -> `studio.usage.request`, exit 2, nothing compared; output `locks` always and `request` only with a request; output schema gains both properties; every existing field and exit code unchanged
- [x] T009 [US2] Mode `request` in tests/cli/studio/reports/diff_locks_check.cpp: request "lead, bars 9-16" took effect with 0 outside; a planted pair with nothing changed inside -> took_effect false; a pad note changed in bar 3 -> outside 1 named {pad, 3}; bad `--request-bars 16-9` -> studio.usage.request; run through the in-process `studio branch diff` command; print `diff_locks_check: OK request`. Mode `combined` (SC-001): drums and bass locked, request "lead, bars 9-16", only the lead changed: both locks identical, took_effect true, changed_outside 0; print `diff_locks_check: OK combined`
- [x] T010 (log: closeout/logs-group-2/group2-green-1af310c7ef.log, backlog.mg_3017.ac01_requested_changed_locked_identical, 1af310c7ef; read: reads-night-2.md section 28) [US2] Register in tests/cli/studio/reports/reports.cmake: `mg_reports_program(diff_locks_check)`; `mg_reports_test(backlog.mg_3017.ac01_requested_changed_locked_identical diff_locks_check combined)`; `mg_reports_test(backlog.mg_3017.ac02_planted_locked_change_rejected diff_locks_check locks)`; `mg_reports_test(backlog.mg_3017.ac03_planted_request_unchanged_rejected diff_locks_check request)`; add MG-3017 to the header comment

## Phase 4b: Research's sentences of 2026-12-25

- [x] T014 Tests first, in tests/cli/studio/reports/diff_locks_check.cpp: mode `renumbered` (four lead notes made again with new ids: request and locked track, note and section show no change), registered as `backlog.mg_3017.ac04_new_ids_same_music`; mode `sections` (two locked sections named Chorus at bars 9 and 25, one changed note in bar 26), registered as `backlog.mg_3017.ac05_two_sections_one_name`; settings_changed, region_locks_not_checked and other_changes in mode `renumbered` or `sections`
- [x] T015 (log: closeout/logs-group-2/group2-green-1af310c7ef.log, backlog.mg_3017.ac04_new_ids_same_music, 1af310c7ef; read: reads-night-2.md section 28) src/workspace/diff_locks.cpp and .h: `noteChanges` with pairing; sections by their own bars; settings_changed; region lock count; other_changes
- [x] T016 (log: closeout/logs-group-2/group2-green-1af310c7ef.log, backlog.mg_3017.ac03_planted_request_unchanged_rejected, 1af310c7ef; read: reads-night-2.md section 28) src/cli/studio/studio_branch.cpp: the new fields in the report and in its schema, with the descriptions of the spec

## Phase 5: Polish

- [x] T011 SC-004: in mode `request`, the report of a pair without locks or request equals the old fields byte for byte plus `"locks": []`
- [x] T012 Rows in tests/governance/gate_core_step/core-step-dropped-tests.tsv for the three tests if the core filter drops them; regenerate and check the interface index (new CLI options of `studio branch diff`)
- [x] T013 Build `mg_core_tests` and the studio CLI through the build token; run `ctest -R "^backlog\.mg_3017\."`, the studio CLI suite and `^governance\.(interface_index|r6_test_honesty)$`
- [x] T017 Planted faults in src/workspace/diff_locks.cpp, local and taken back, each to be seen red: controller events compared by number only (ac02); the request's bars ignored (ac03); notes compared by id only (ac04); locked sections looked up by name (ac05); a lock left out of the list (ac02: the chord) Seen so far (closeout/logs-group-2/README.md, section 2): ac03, ac04 and ac05 were red with a real older version. ac01 and cli.locked_song_user_path were red only because the older command has no `--request-bars`; that shows a missing way in, not that a wrong answer is caught. ac02 was red only against an empty copy, which is no proof; its fault is section 11 of closeout/plants-ready.md (Decision 494, 2026-12-31: not a risk area; no further planted run is claimed here, the ordinary cases of diff_locks_check.cpp are enough.)
- [x] T018 Regenerate the command catalog (governance.r6_studio_catalog_docs), the CLI reference and the interface index in the last lists commit

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005/T006 -> T007 -> T008 -> T009 -> T010 -> T014 -> T015 -> T016 -> T011..T013. US2 shares the source file with US1, so it follows it.

## Parallel opportunities

T005 (test file) beside T004 (core file).

## Implementation strategy

MVP: US1 (lock section). Then US2 (request), then polish.
