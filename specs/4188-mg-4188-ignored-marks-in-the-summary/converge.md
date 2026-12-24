# Outside converge: MG-4188

- date 2026-12-24
- commit fc642405e1
- batch batch-00
- outcome converged

Entry points. (P) `midigenesis factory post`: factory_post_cli.cpp:123 `cmdPost` -> :165 `fp::postReply`
(factory_post.cpp:811) -> :597-603 (`checkOptions.marks = o.checkMarks`; entries only when the check reads marks and the
chart is accepted) -> :428 `unplayedRemarks` -> chart check chart_check.cpp:463 -> :397 `unplayedCounts`
(`isUnplayedControlCode` :400, `notesOn` :378 with copies counted once, `markedGridNames` :358 for G lines, lines sorted
:412); printed as `note <code>: ...` factory_post_cli.cpp:175 and factory_cli.cpp:488. (R) `factory rebuild`:
factory_cli.cpp:598 -> factory_rebuild.cpp:174 (event "remarks"). (S) `factory status` (run's song list):
factory_batch_cli.cpp:440-452 -> factory_songs.cpp:60-71 (`ignoredMarks`, cleared by every rebuild :65) and :102
`ignoredMarkTotals`. (W) studio Song factory panel: factory_panel.cpp:484-485 (row), :542-551 (notes), :642.
(V) `factory reprove`: factory_reprove.cpp:594 sets `checkMarks` from the filed rules version.

| Item | (a) caller from entry point (file:line chain) | (b) gate test (name; labels; result) | (c) promise texts; checked? | Gap |
|---|---|---|---|---|
| FR-001 collect the five unplayed-control codes after a clean check (ready or held) | (P) -> factory_post.cpp:603 -> chart_check.cpp:397-400 | core.factory_marks_record (fixtures short, not_carried, rest_only, outside, ramp, two; held song factory_marks_check.cpp:160-179); cli.factory_marks; tier_gate; Passed | codes spelled as the check; checked | no |
| FR-002 one entry per code: lines, count, unit; copy counted once; G-line names; refused chart none | (P) -> chart_check.cpp:358-412; factory_post.cpp:603 (`check.accepted`) | core.factory_marks_record (PAT copies check.cpp:72, GTL :64, refused :145-158); core.unspecified_order (order_sites.tsv:205-206); tier_gate; Passed | "<code>: <count> <unit> on line(s) <lines>"; checked | no |
| FR-003 run summary per song and run total per code | (S) factory_batch_cli.cpp:447-452 -> factory_songs.cpp:102 | core.factory_marks_songs; cli.factory_marks (status lines); tier_gate; Passed | `<code>: <count> <unit> in <n> song(s)`; checked in cli.factory_marks | no |
| FR-004 post.json "remarks" after MG-4253's, rebuild event "remarks", only when not empty, no record.json rewrite, no new event kind | (P) factory_post.cpp:600-603; (R) factory_rebuild.cpp:174 | core.factory_marks_record; cli.factory_marks (post and rebuild, factory_marks.cmake:129); tier_gate; Passed | - | no |
| FR-005 no reason, state, MIDI, count, hold, retry or send change | (P) remarks only | core.factory_marks_record (twin :194, held :176-179); core.factory_marks_planted; cli.factory_deliver; tier_gate; Passed | - | no |
| FR-006 song without remarks: no new event or field | (P) | core.factory_marks_record (plain1-3 :103); cli.factory_marks; tier_gate; Passed | - | no |
| FR-007 older records check clean, read as no remarks | (S) factory_songs.cpp:66 (absent list); (V) factory_reprove.cpp:594 | core.factory_marks_songs (song 003); core.chart_rules_versions_reprove (chart_rules_versions_check.cpp:159-160); core.factory_reprove; tier_gate; Passed | - | no |
| FR-008 entries hold no chart text | chart_check.cpp UnplayedCount message | core.factory_marks_record (:115 "the message carries chart text"); tier_gate; Passed | - | no |
| FR-009 `note` lines and the Song factory panel show the entries | (P) factory_post_cli.cpp:175, factory_cli.cpp:488; (W) factory_panel.cpp:484-551 | cli.factory_marks; test_factory_panel (:394-411); tier_gate; Passed | "clean; 1 kind of mark with no effect", "Mark with no effect: ..."; checked (test_factory_panel.cpp:405-411) | no |
| SC-001 5 mock songs, exact counts, entry limited to code/lines/count/unit | (P) | core.factory_marks_record; tier_gate; Passed | checked | no |
| SC-002 two planted faults fail | n/a (test) | core.factory_marks_planted; cli.factory_marks_planted; tier_gate; Passed | - | no |
| SC-003 twin with/without: same state and counts, no send | (P) mock | core.factory_marks_record; tier_gate; Passed | - | no |
| SC-004 3 songs without remarks: no field, no event, same state | (P) | core.factory_marks_record; cli.factory_marks; tier_gate; Passed | - | no |
| SC-005 every factory fixture folder checks clean | (S) | core.factory_marks_songs; tier_gate; Passed | - | no |

## Gaps

None. Notes: tasks.md T002, T005, T011, T014-T018, T021-T028 are still unticked, but the code and tests they name are
on disk and the tests ran in the gate (fixtures in tests/fixtures/factory_marks, registrations, honesty-reasons.json
entry, order_sites.tsv rows, reprove test, panel rows); ticking is the author's job. The author's note that T011 was not
built is superseded: test_factory_panel passed in gate 2.

## Earlier converge (author's, kept)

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
- Settled: FR-001 once named four MG-4187 codes "once MG-4187 is merged". They are notes under the lead's decision 1, and
  the clarify step dropped them; the code reads isUnplayedControlCode, so it collects the five codes of FR-001.
- Both branches edit src/mgl/chart_check.cpp and src/orchestration/factory_post.cpp. The exact resolution is in
  C:/GIT/MidiGenesis-tmp/rechecks/merge-4187-4188.md.
- Still open: T011 (built, run and planted), T018 (governance.r6_test_honesty in the integration build), T021 and T022.
  The reader's boxes CHK006 and CHK011 (design.md) and the requirements.md item also stay open. CHK011 now asks
  about the limit of 5 entries.
