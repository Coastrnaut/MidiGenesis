# Tasks: A finished song names the marks that had no effect (MG-4188)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/remarks.md in this folder
**Tests**: requested (red first, mock song folders, planted faults). No build until every test and fix is written;
then one shared build (lead) with the regex of T021.

## Phase 1: Setup

- [ ] T001 Merge round2/factory-2 35f57f9111 (acd7's joint tip, lead 2026-12-23; replaces 45f754ec7a) into the new branch feat/mg-4188-factory-marks (not the MG-4187 branch) in one go; resolve src/mgl/chart_codes.cpp, src/mgl/chart_check.cpp and include/midigenesis/mgl/chart_check.h against MG-4187 (keep both sides: MG-4253's rows and MG-4187's codes and rules versions); commit the merge at once
- [ ] T002 Record base hashes: write tests/fixtures/factory_marks/ with 6 made-up mock song folders (5 with one code each from FR-001, 1 with two codes) and 3 without remarks, charts only, no real song names

## Phase 2: Foundational

- [ ] T003 Add a per-finding count to the chart check (notes the mark or line concerns, controls for the control codes) in include/midigenesis/mgl/chart_check.h and src/mgl/chart_check.cpp, beside `filledRows`; no finding text or code changes
- [ ] T004 One helper that turns a ChartCheck into ignored-mark entries (`code`, `lines` sorted unique, `count` >= 0, `unit` "notes" or "controls", `message` "<code>: <count> <unit> on line(s) <lines>"), codes from `isUnplayedControlCode`, one per code in first-found order, in src/orchestration/factory_post.cpp next to filledRowRemarks

## Phase 3: User Story 1 - the record and the summary name the remarks (P1)

**Independent test**: post step on a mock song with 4 short marks on one G line; post.json and the warning lines name `chart.mark.short_ignored`, its line and 4 notes.

- [ ] T005 [P] [US1] Red core test tests/core_standalone/factory_marks_check.cpp (modes record, rebuild, songs, planted) over tests/fixtures/factory_marks/; it also asserts that an entry's message holds only the code, count, unit and line numbers (FR-008)
- [ ] T006 [P] [US1] Red CLI driver tests/cli/factory_marks.cmake: factory post and rebuild print `warning <message>` per entry after MG-4253's lines; the run listing prints `<code>: <count> <unit> in <n> song(s)`
- [ ] T007 [US1] post.json: append the entries after filledRowRemarks in src/orchestration/factory_post.cpp; no reason is added
- [ ] T008 [US1] Rebuild event "remarks": append the entry messages after MG-4253's strings in src/orchestration/factory_rebuild.cpp; RebuildResult gains the entries (include/midigenesis/orchestration/factory_record.h)
- [ ] T009 [US1] SongEntry gains `ignoredMarks` from the newest scores step or rebuild event, read beside filledRows, in include/midigenesis/orchestration/factory_songs.h and src/orchestration/factory_songs.cpp
- [ ] T010 [US1] CLI: print the entries as `warning ...` lines in src/cli/factory_cli.cpp and src/cli/factory_post_cli.cpp; the run total per code where the run's songs are listed
- [ ] T011 [US1] Studio panel: show the entries as filledRows are shown, in src/gui/factory_panel.cpp (display only)
- [ ] T012 [US1] Planted faults in T005/T006: entry not written; summary drops the entry; each must fail

## Phase 4: User Story 2 - no state change (P1)

- [ ] T013 [US2] In T005: a remarked mock song and its twin without the mark have the same post.json state and reasons, the same song state and the same run counts (SC-003)
- [ ] T014 [US2] In T005: a mock song held for another reason that also has entries stays held for that reason only, with the entries written

## Phase 5: User Story 3 - songs without remarks keep today's record (P2)

- [ ] T015 [US3] In T005: the 3 mock songs without remarks give post.json and events.jsonl byte-identical to the hashes recorded in T002 with fixed times (SC-004)
- [ ] T016 [US3] In T005: a song folder filed before the feature checks clean and lists no entries (FR-007); every factory fixture folder checks clean (SC-005)

## Phase 6: Polish

- [ ] T017 [P] Register core.factory_marks_{record,rebuild,songs,planted} and cli.factory_marks, cli.factory_marks_planted in tests/core_standalone/CMakeLists.txt and tests/cli/CMakeLists.txt
- [ ] T018 [P] honesty-reasons.json entry for factory_marks.cmake (tests/r6/end_user_paths/honesty-reasons.json) and sorted rows in tests/governance/gate_core_step/core-step-dropped-tests.tsv for tests the core filter drops
- [ ] T019 [P] Docs: the remarks list in the factory record contract readers (docs/cli/README.md factory section)
- [ ] T020 Regenerate the interface index if a CLI output schema changed
- [ ] T021 Ask the lead for the one shared build; targeted regex `^(core\.factory_marks_|cli\.factory_marks|core\.factory_|cli\.factory_|core\.chart_marks_|cli\.chart_marks|governance\.(interface_index|r6_test_honesty))`
- [ ] T022 Converge: table of each FR/SC/AC with file:line or test

## Dependencies

T001 before everything (the base changes the same files). T002 before T005/T006. T003-T004 before US1 fixes.
US2 and US3 are checks inside the same test program and follow US1's fixes. factory_run.cpp is not touched.

## Parallel

T005 and T006 (different files); T017-T019.

## Strategy

MVP is US1 with US2 and US3 checks in the same test; one shared build after T020.
