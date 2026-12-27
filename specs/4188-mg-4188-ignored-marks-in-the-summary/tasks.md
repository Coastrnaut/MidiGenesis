# Tasks: A finished song names the marks that had no effect (MG-4188)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/remarks.md in this folder
**Tests**: requested (red first, mock song folders, planted faults). No build until every test and fix is written;
then one shared build (lead) with the regex of T021.

## Phase 1: Setup

- [x] T001 Merge round2/factory-2 35f57f9111 (acd7's joint tip, lead 2026-12-23; replaces 45f754ec7a) into the new branch feat/mg-4188-factory-marks (not the MG-4187 branch) in one go; resolve src/mgl/chart_codes.cpp, src/mgl/chart_check.cpp and include/midigenesis/mgl/chart_check.h against MG-4187 (keep both sides: MG-4253's rows and MG-4187's codes and rules versions); commit the merge at once
- [X] T002 Write tests/fixtures/factory_marks/ with 6 made-up charts (5 with one code each from FR-001, 1 with two codes) and 3 without remarks, charts only, no real song names; no base hashes (SC-004 compares no bytes) (reopened: reader V found no hashes written) (reader tick01, 2026-12-24: tests/fixtures/factory_marks/ holds not_carried, outside, ramp, rest_only, short, two and plain1-3)

## Phase 2: Foundational

- [x] T003 Add a per-finding count to the chart check (notes the mark or line concerns, controls for the control codes) in include/midigenesis/mgl/chart_check.h and src/mgl/chart_check.cpp, beside `filledRows`; no finding text or code changes
- [x] T004 One helper that turns a ChartCheck into ignored-mark entries (`code`, `lines` sorted unique, `count` >= 0, `unit` "notes" or "controls", `message` "<code>: <count> <unit> on line(s) <lines>"), codes from `isUnplayedControlCode`, one per code in first-found order, in src/orchestration/factory_post.cpp next to filledRowRemarks

## Phase 3: User Story 1 - the record and the summary name the remarks (P1)

**Independent test**: post step on a mock song with 4 short marks on one G line; post.json and the warning lines name `chart.mark.short_ignored`, its line and 4 notes.

- [X] T005 [P] [US1] Red core test tests/core_standalone/factory_marks_check.cpp (modes record, songs, planted; the rebuild is covered by cli.factory_marks, there is no rebuild mode) over tests/fixtures/factory_marks/; it also asserts that an entry's message holds only the code, count, unit and line numbers (FR-008) (reader tick01, 2026-12-24: core.factory_marks_record, core.factory_marks_songs, core.factory_marks_planted Passed)
- [x] T006 [P] [US1] Red CLI driver tests/cli/factory_marks.cmake: factory post and rebuild print `note <message>` per entry after MG-4253's lines; the run listing prints `<code>: <count> <unit> in <n> song(s)`
- [x] T007 [US1] post.json: append the entries after filledRowRemarks in src/orchestration/factory_post.cpp; no reason is added
- [x] T008 [US1] Rebuild event "remarks": append the entry messages after MG-4253's strings in src/orchestration/factory_rebuild.cpp; RebuildResult gains the entries (include/midigenesis/orchestration/factory_record.h)
- [x] T009 [US1] SongEntry gains `ignoredMarks` from the newest scores step or rebuild event, read beside filledRows, in include/midigenesis/orchestration/factory_songs.h and src/orchestration/factory_songs.cpp
- [x] T010 [US1] CLI: print the entries as `note ...` lines in src/cli/factory_cli.cpp and src/cli/factory_post_cli.cpp; the run total per code where the run's songs are listed
- [X] T011 [US1] Studio panel: show the entries as filledRows are shown, in src/gui/factory_panel.cpp (display only) (reader tick01, 2026-12-24: src/gui/factory_panel.cpp:484-485, :542-551; test_factory_panel Passed)
- [x] T012 [US1] Planted faults in T005/T006: entry not written; summary drops the entry; each must fail

## Phase 4: User Story 2 - no state change (P1)

- [x] T013 [US2] In T005: a remarked mock song and its twin without the mark have the same post.json state and reasons, the same song state and the same run counts (SC-003)
- [X] T014 [US2] In T005: a mock song held for another reason that also has entries stays held for that reason only, with the entries written (reopened: the test was half there; now record mode's held song, not yet run) (reader tick01, 2026-12-24: factory_marks_check.cpp:160-179; core.factory_marks_record Passed)

## Phase 5: User Story 3 - songs without remarks keep today's record (P2)

- [X] T015 [US3] In T005 and cli.factory_marks: the 3 mock songs without remarks have no `remarks` field in post.json and none in their events (SC-004; no byte comparison) (reopened: the ticked text promised byte identity) (reader tick01, 2026-12-24: core.factory_marks_record and cli.factory_marks Passed)
- [X] T016 [US3] In T005 (songs mode): song 003, which holds what a folder filed before the feature holds (no `remarks` in post.json or its scores event), lists no entries, and every listed song checks clean (FR-007, SC-005); tests/fixtures holds no other factory song folder (reopened: no such check existed) (reader tick01, 2026-12-24: factory_marks_check.cpp:242-250; core.factory_marks_songs Passed)

## Phase 6: Polish

- [X] T017 [P] Register core.factory_marks_{record,songs,planted} (no rebuild mode: cli.factory_marks covers the rebuild) and cli.factory_marks, cli.factory_marks_planted in tests/core_standalone/CMakeLists.txt and tests/cli/CMakeLists.txt (reader tick01, 2026-12-24: registered in tests/core/CMakeLists.txt:2678-2679 and tests/cli/CMakeLists.txt:570-578; all five Passed)
- [X] T018 [P] honesty-reasons.json entry for factory_marks.cmake (tests/r6/end_user_paths/honesty-reasons.json) and sorted rows in tests/governance/gate_core_step/core-step-dropped-tests.tsv for tests the core filter drops (reader tick01, 2026-12-24: honesty-reasons.json:99-101, core-step-dropped-tests.tsv:996-997; governance.r6_test_honesty Passed)
- [x] T019 [P] Docs: the remarks list in the factory record contract readers (docs/cli/README.md factory section)
- [x] T020 Regenerate the interface index if a CLI output schema changed
- [x] T021 Ask the lead for the one shared build; targeted regex `^(core\.factory_marks_|cli\.factory_marks|core\.factory_|cli\.factory_|core\.chart_marks_|cli\.chart_marks|governance\.(interface_index|r6_test_honesty))` (reader judge B, 2026-12-24: right; gate 3 20261224T145510Z)
- [X] T022 Converge: table of each FR/SC/AC with file:line or test (reader tick01, 2026-12-24: specs/4188-mg-4188-ignored-marks-in-the-summary/converge.md tables)

## Phase 7: Reader V repairs (2026-12-23)

- [X] T023 A copied pattern's notes count once (src/mgl/chart_check.cpp notesOn); record mode: short.mgchart with two copies gives 4, with a plant (reader tick01, 2026-12-24: src/mgl/chart_check.cpp:378; factory_marks_check.cpp:127-131, plant "a copied pattern counted again"; core.factory_marks_record and core.factory_marks_planted Passed)
- [X] T024 On a G line count the names that carry the mark (src/mgl/chart_check.cpp markedGridNames); record mode: a GTL grid with one ' among eight gives 1 (reader tick01, 2026-12-24: src/mgl/chart_check.cpp:358; factory_marks_check.cpp:64; core.factory_marks_record Passed)
- [X] T025 Every rebuild event clears the listed entries (src/orchestration/factory_songs.cpp); cli.factory_marks: song 002 rebuilt from its twin lists none (reader tick01, 2026-12-24: src/orchestration/factory_songs.cpp:60-67; tests/cli/factory_marks.cmake:129; cli.factory_marks Passed)
- [X] T026 A refused chart gets no entries (src/orchestration/factory_post.cpp); record mode: short.mgchart with one bad grid line, with a plant (reader tick01, 2026-12-24: src/orchestration/factory_post.cpp:603; factory_marks_check.cpp:145-158, plant "entries for a refused chart"; core.factory_marks_record and core.factory_marks_planted Passed)
- [X] T027 tests/core_standalone/order_sites.tsv: the row for the sort of the entry's line numbers; core.unspecified_order in the test pattern (reader tick01, 2026-12-24: tests/core_standalone/order_sites.tsv:205-206; core.unspecified_order Passed)
- [X] T028 In the merge with MG-4187: entries only when the check reads marks (`o.checkMarks`), so `factory reprove` of a song filed under /3 to /9 is clean; a reprove test (merge-4187-4188.md) (reader tick01, 2026-12-24: src/orchestration/factory_post.cpp:597-603; tests/core_standalone/chart_rules_versions_check.cpp:9-10; core.chart_rules_versions_reprove Passed)

## Dependencies

T001 before everything (the base changes the same files). T002 before T005/T006. T003-T004 before US1 fixes.
US2 and US3 are checks inside the same test program and follow US1's fixes. factory_run.cpp is not touched.

## Parallel

T005 and T006 (different files); T017-T019.

## Strategy

MVP is US1 with US2 and US3 checks in the same test; one shared build after T020.
