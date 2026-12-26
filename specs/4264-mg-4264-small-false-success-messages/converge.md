# Outside converge: MG-4264 (small false success messages)
Date: 2026-12-24. Commit: fc642405e1 (gate 2, MG-1807 run 20261224T082002Z). Batch: batch-02 (outside reader, decision 446, dialogue A, A3; group-brief 5b).
Outcome: gaps (5)
All five messages are made on the real command paths and cli.small_messages runs those commands as a person does, checks the exact sentences and passed in gate 2. Missing: the byte-for-byte comparison of good replies and files with the program of before (FR-007, FR-008, SC-003), the red run on the old program (SC-002), and a test that the command pages name the messages (FR-009).

Names. main = src/cli/main.cpp; script = tests/cli/small_messages.cmake (cli.small_messages, registered tests/cli/CMakeLists.txt:2640); midi check = tests/core_standalone/song_open_check.cpp (backlog.mg_4264.left_out_tracks_are_named, tests/workspace_import.cmake:30); flow = tests/cli/studio/song/song_flow_check.cpp (core.r6_studio_song_flow). The script calls `midigenesis` and `midigenesis_ws` binaries with the person's arguments, so its checks are on product output. All tests below have label tier_gate and Passed in gate 2.

| Item | (a) Caller from a product entry point | (b) Gate test (labels, result) | (c) Promise texts, checked by | Gap |
|---|---|---|---|---|
| FR-001 | `midigenesis chart-import` main:3856 -> main:2722 cmdChartImport -> src/mgl/chart_import.cpp:91-92 (names from src/midi/smf.cpp:215, sentence smf.cpp:223 leftOutTracksText) -> report chart_import.cpp:760, :771 -> warning main:2748 | cli.small_messages (tier_gate, Passed): script:76-95 count, names, numbers; backlog.mg_4264.left_out_tracks_are_named (tier_gate, Passed): midi check +16, +28, +46-48 (300 tracks, 256 named, "and 44 more") | "warning: chart.import.tracks_left_out: the file has 2 more tracks than its header names, not imported: \"KEYS\" (track 3), track 4", checked script:77 | none |
| FR-002 | `midigenesis_ws studio album add-track --song` src/cli/studio/studio_album_export.cpp:1002 ws::songWarnings (src/workspace/legacy_import.cpp:148) <- src/midi/song_open.cpp:197 note with the names | cli.small_messages (tier_gate, Passed): script:101-104 | "import.tracks_left_out: <same sentence>", checked script:103 | none |
| FR-003 | `midigenesis song-from-source` main:3866 -> main:2340 cmdSongFromSource -> src/arrange/song_from_source.cpp:443 | cli.small_messages (tier_gate, Passed): script:116-150, four reasons, good plan without notes | "note: arrangement.role_missing: section \"one\" lists strings, but no note of it sounds there: ...", checked script:120, :122, :136, :146 | none |
| FR-004 | `midigenesis_ws studio song create` src/cli/studio/studio_song.cpp:814 `unused_words`, :815 warning (composer::unusedWordsText) | cli.small_messages (tier_gate, Passed): script:156-168; core.r6_studio_song_flow (tier_gate, Passed): flow:364 (targets), flow:482 (a model's plan) | "no effect on this song: tuba, violin", checked script:165 | none |
| FR-005 | `midigenesis mgl fill` main:3716 -> src/cli/mgl_cli.cpp:1460 -> mgl_cli.cpp:1210 note; help mgl_cli.cpp:119 | cli.small_messages (tier_gate, Passed): script:172-200 (note, old plan file, dry run, a fill that changes nothing, help) | "the fill is only in the project file; the plan file is the plan without it, ...", checked script:175; help sentence checked script:200 | none |
| FR-006 | `midigenesis score-check` main:3841 -> main:1290; `midigenesis validate` main:3837 -> main:944; both -> src/export/musicxml_import.cpp:332 -> :377-385 findPartsWithoutMusic | cli.small_messages (tier_gate, Passed): script:218-249 (cut, odd, hollow, whole) | "the score lists the part \"BASS\", but the file has no music for it", checked script:224, :226 (validate), :243 (hollow) | none |
| FR-007 | every new field and line is made only in its own case (paths above) | cli.small_messages checks only that the new texts are absent in good cases (script:96-98, :105, :150, :168-169, :180, :198, :245-249); no comparison with the replies of before (T018 open) | none | partial: byte-for-byte not tested |
| FR-008 | no note-making code changed (reading) | cli.small_messages checks exit 0 for every run (script:22-27); no comparison of songs, charts, plans and projects with the program of before (T018 open) | none | partial: files not compared |
| FR-009 | docs/cli/README.md:285, :2734, :2782, :3326, :3699, :5022; docs/mgl/README.md:174 | governance.r6_studio_catalog_docs (generated-staleness,tier_fast,tier_gate, Passed) and core.r6_studio_catalog_schema (tier_gate, Passed) check only the generated catalog, not these page sentences | page sentences not checked by any test | no test of the pages |
| FR-010 | messages are fixed words plus names from the file or request (smf.cpp:223, song_from_source.cpp:443, studio_song.cpp:815, mgl_cli.cpp:1210, musicxml_import.cpp:385) | cli.small_messages (tier_gate, Passed): every sentence is compared in full (script:77, :120, :165, :175, :224), which leaves no room for a path | as FR-001..FR-006 | none |
| SC-001 | as FR-001..FR-006 | backlog.mg_4264.left_out_tracks_are_named (tier_gate, Passed): midi check +46-48; cli.small_messages (tier_gate, Passed) | as above | none |
| SC-002 | as FR-001..FR-006 | cli.small_messages runs each command as a person does (Passed), but "fails on the program of before" is not shown: red run T016 and planted faults T015, T022 are open | none | not shown red |
| SC-003 | as FR-007 | none compares the good replies with those of before (T018 open) | none | not tested |

## Gaps
- FR-007: the good replies are not compared byte for byte with the program of before (T018).
- FR-008: the songs, charts, plans and projects are not compared with the program of before (T018).
- FR-009: no test checks that the command pages name the five messages.
- SC-002: no red run on the program of before and no planted fault run (T015, T016, T022).
- SC-003: no byte-for-byte comparison of the good cases (T018).

## Group 16 converge (2026-12-24, feat/group-16-midi-export)
Outcome: converged. The five gaps above are closed on this branch's build:
- FR-009: cli.small_messages section 6 reads docs/cli/README.md and docs/mgl/README.md for every message name and the fill
  sentence (T023). Passed (group-logs/g16 final.log, green-4264.log).
- SC-002: the script run on the program of before (drop build-proto-1996e5c352) fails at every message part: chart-import,
  studio album add-track, song-from-source (three reasons), song create, mgl fill, score-check and validate (25 failures,
  spec-handover/red-4264-old-program-g16.log); green on this build (T016).
- T015, T022: each of the nine planted faults in spec-handover (planted-4264-*.patch) makes a named part fail:
  red-4264-small_messages-g16.log (six together) and red-4264b-small_messages-g16.log (part-without-bar at
  "score-check: a part without a bar", fill-note-always at "good: mgl fill that changes no note", wrong-reason at
  "song-from-source: an engine without a note"); left-out-silent in red-g16-plants.log.
- FR-007, FR-008, SC-003 (T018): spec-handover/mg4264-before-compare.cmake run against the same drop
  (mg4264-before-compare-run.log): every written file is equal (11 of 11); exit codes are equal; the 7 differing good
  replies differ only in time-based ids, the workspace schema 11 -> 12, MGL track names in quotes and the engine_swaps
  fields of other features, none in an MG-4264 message.
