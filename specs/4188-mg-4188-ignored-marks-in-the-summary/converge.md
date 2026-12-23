# Converge: MG-4188 (2026-12-23, slot agent-alias, branch feat/mg-4188-factory-marks)

State: tip 43895e9f43. The code up to cb9c1775b8 is built and tested. Logs are in
C:/GIT/MidiGenesis-tmp/agent-alias-scratch/ (outside the repository):
- build4188c.log: the build.
- test4188.log: core.factory_marks_record, _songs and _planted pass.
- test4188c.log: cli.factory_marks, cli.factory_marks_planted and cli.factory_deliver pass, at 6f403823b8.
- test4188b.log: governance.interface_index passes. governance.r6_test_honesty still fails there, because the programs it
  reads are not built in this slot.

The merge 6e5529bc9a and the Song factory panel rows of 43895e9f43 (T011, tests/gui/test_factory_panel.cpp) are not built
yet. Their planted patch, factory_panel_mg4188_planted.patch in the same folder, has not run yet either.

| Item | Met by (code) | Test |
|---|---|---|
| FR-001 collect the unplayed-control codes of the filed chart | src/mgl/chart_check.cpp:286 (unplayedCounts, by isUnplayedControlCode), :346 | core.factory_marks_record (tests/fixtures/factory_marks: short, not_carried, rest_only, outside, ramp, two) |
| FR-002 one entry per code: lines, count, unit | chart_check.cpp:248 (listedLines), :270 (notesOn), :307 (message); include/midigenesis/mgl/chart_check.h (UnplayedCount) | core.factory_marks_record (exact counts per fixture) |
| FR-003 run summary per song and a run total per code | src/orchestration/factory_songs.cpp:63-69 (SongRow::ignoredMarks), :100 (ignoredMarkTotals); src/cli/factory_batch_cli.cpp:415 | core.factory_marks_songs, cli.factory_marks |
| FR-004 post.json "remarks" after MG-4253's, rebuild event "remarks", no new event kind | src/orchestration/factory_post.cpp:380 (unplayedRemarks), :736 (appended after filledRowRemarks); src/orchestration/factory_rebuild.cpp:151, :170 | core.factory_marks_record, cli.factory_marks (post and rebuild) |
| FR-005 a remark adds no reason and changes no state, MIDI or count | factory_post.cpp:736 (remarks only, no reason) | core.factory_marks_record (the twin has the same reasons and state), core.factory_marks_planted (planted: a reason added), cli.factory_deliver |
| FR-006 a song without remarks gets no new field or event | factory_post.cpp:736 (written only when not empty) | core.factory_marks_record (plain1-3: no "remarks"), core.factory_marks_planted (planted: an empty list written) |
| FR-007 older records check clean, read as no remarks | factory_songs.cpp:63 (absent list = none) | core.factory_marks_songs; every factory fixture folder (T016) |
| FR-008 no chart text in an entry | UnplayedCount::message() at chart_check.cpp:307 (code, count, unit, line numbers only) | core.factory_marks_record (the message holds no chart text) |
| FR-009 `note <code>: ...` lines and the Song factory panel | src/cli/factory_cli.cpp:477, src/cli/factory_post_cli.cpp:173 (note, never warning); src/gui/factory_panel.cpp:482-483 (row count), :538 (notes field) | cli.factory_marks; gui test_factory_panel songs 008 and 009 (T011, not built yet) |
| SC-001 five codes, exact counts | as FR-001, FR-002 | core.factory_marks_record (5 of 5 and the song with two codes) |
| SC-002 planted: entry not written, summary drops it | tests/core_standalone/factory_marks_check.cpp:218 (planted mode) | core.factory_marks_planted, cli.factory_marks_planted |
| SC-003 twin with and without: same state and counts, no send | as FR-005 | core.factory_marks_record (mock only) |
| SC-004 three songs without remarks: no field, no event, same state as the twin | as FR-006 | core.factory_marks_record (plain1, plain2, plain3) |
| SC-005 every fixture folder checks clean | factory_songs.cpp (reads only) | T016 in core.factory_marks_songs |
| US1/AC1-AC3 | as FR-001 to FR-003 | core.factory_marks_record, _songs, _planted, cli.factory_marks |
| US2/AC1-AC2 | as FR-005 | core.factory_marks_record, cli.factory_deliver (index note) |
| US3/AC1-AC2 | as FR-006, FR-007 | core.factory_marks_record, core.factory_marks_songs |
| ledger AC-1 | as FR-003, FR-009 | as US1 |
| ledger AC-2 | as FR-005 | as US2 |
| ledger AC-3 | as FR-006 | as US3 |

Gaps:
- FR-001 still names four MG-4187 codes "once MG-4187 is merged": `chart.mark.exact_ignored`, `chart.option.len_unused`,
  `chart.option.copy_unused` and `chart.swing.compound_metre`. Under the lead's decision 1 of 23 December (MG-4187 FR-012)
  these are notes, not unplayed controls. The code reads isUnplayedControlCode, so it will collect only the five codes after
  the merge. The spec sentence should drop that clause in a clarify step, if the lead agrees.
- Both branches edit src/mgl/chart_check.cpp and src/orchestration/factory_post.cpp. The merge with MG-4187 has to be
  resolved by hand once, in one go.
- Still open: T011 (built, run and planted), T018 (governance.r6_test_honesty in the integration build), T021 and T022.
  The reader's boxes CHK006 and CHK011 (design.md) and the requirements.md item also stay open. CHK011 still asks about
  the 20-entry limit the spec dropped.
