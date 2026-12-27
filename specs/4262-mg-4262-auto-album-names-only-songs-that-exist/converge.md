# Outside converge: MG-4262

- date 2026-12-24
- commit fc642405e1
- batch batch-00
- outcome gaps (4)

Entry points: `studio auto album` = src/cli/studio/studio_auto.cpp:1118 (catalog row) -> `cmdAutoAlbum` :910 -> `checkTrackPlans` :976
(src/composer/autonomous_album.cpp:127) -> `AutonomousAlbum::run` :984 (autonomous_album.cpp:363) -> notes as warnings :988. App: studio window,
roles view, tab "Album loop" (src/gui/role_views_host.cpp:129-131) -> Run button (src/gui/album_loop_panel.cpp:82) -> `runAlbumOnStore`
(album_loop_panel.cpp:160 -> src/composer/album_loop_view.cpp:81, check :83). `studio auto album-status` = studio_auto.cpp:1160 -> `cmdAutoAlbumStatus`
:698 -> `albumLoopView` :707 (album_loop_view.cpp:26, lists :62-77). `midigenesis_ws album add-track` = src/cli_ws/ws_cli.cpp:137 -> :2108-2117.
`studio album add-track` = src/cli/studio/studio_album_export.cpp:1585 -> :1002-1005. `studio auto run` = studio_auto.cpp:1112 -> `cmdAutoRun` :285 -> `addSwaps` :482-485.
Tests: `script` = cli.album_names_real_songs (tests/cli/CMakeLists.txt:2634; tests/cli/studio/auto_album/album_names_real_songs.cmake);
`track check` = core.r6_album_missing_track (tests/core/CMakeLists.txt:2093; tests/r6/autonomy/album/album_missing_track_check.cpp);
`panel test` = test_album_loop_panel (tests/composer.cmake:136-138; tests/gui/test_album_loop_panel.cpp). All three tier_gate, Passed in gate 2.

| Item | (a) caller from entry point (file:line chain) | (b) gate test (name; labels; result) | (c) promise texts; checked? | Gap |
|---|---|---|---|---|
| FR-001 compile every text first | `studio auto album`: studio_auto.cpp:1118 -> :910 -> :976 -> autonomous_album.cpp:127, before `services` :978 | script `refusal(...)` :122-125; tier_gate; Passed | - | no |
| FR-002 refused, every bad track, line/code/message, exit 5 | as FR-001; message built autonomous_album.cpp:132-136 | script :108 (exit 5), :113, :122-125; track check `checkApp` (both named); tier_gate; Passed | "track tN \"Title\" (line L): [code] ... Nothing was written."; yes (script :113, :122; checkApp) | no |
| FR-003 nothing written, no provider | check at studio_auto.cpp:976 before `services(inv)` :978 and `album.run` :984 | script :102-104 (workspace hash before/after); track check `checkNoRequest` :84; tier_gate; Passed | - | no |
| FR-004 command and app | CLI as FR-001; app: role_views_host.cpp:129 -> album_loop_panel.cpp:82 -> :160 -> album_loop_view.cpp:83 | track check `checkApp` :63; panel test `badBriefWritesNothing`; tier_gate; Passed | panel "Not started: %1. Nothing was written." (album_loop_panel.cpp:116); checked by checkApp on the message, panel text by badBriefWritesNothing | no |
| FR-005 no song for missing track, place kept | `AutonomousAlbum::run` autonomous_album.cpp:463 (album), :501 (missing list); reached from studio_auto.cpp:984 and album_loop_panel.cpp:160, but no input makes a first pass fail (Clarifications) | track check `checkMissing` :98 (track_branches `""`) :117; tier_gate; Passed | - | no (tested on the run itself, as the Clarifications decide) |
| FR-006 `tracks_missing`, other outcome kept, command succeeds, warning | autonomous_album.cpp:507; warning lines `notes()` :175-182 -> studio_auto.cpp:988 | track check `checkMissing` :116, `checkOthers` :132-135; tier_gate; Passed | "track tN ... has no song (code); the album is saved without it"; yes (track check notes) | no |
| FR-007 other songs stay | autonomous_album.cpp:463-467 | track check `checkMissing` (first song hash); tier_gate; Passed | - | no |
| FR-008 warnings of the final song, four commands | ws_cli.cpp:2108; studio_album_export.cpp:1002; studio_auto.cpp `cmdAutoRun` reply; autonomous_album.cpp:504 -> studio_auto.cpp:988; after repair src/orchestration/autonomy/autonomy_loop.cpp:62, :914 | script cases silent/swapped/good :157-200; track check `checkRepairs` :169, `checkRenewed` :233; core.note_warnings; all tier_gate; Passed | compiler warning text with the part name; yes (script) | no |
| FR-008 panel list, screen-reader name, words, unreadable record; album-status | panel album_loop_panel.cpp:57-60, :93, :221-235, :255-256; album-status studio_auto.cpp:1160 -> :707 -> album_loop_view.cpp:62-77 | panel test `enginesAreTold`, `missingTrackIsNamed` (:324, :385-391), `unreadableRecordIsTold`; tier_gate; Passed | "Missing songs and warnings", "not every track has a song", "Track %1 has no song; the album is saved without it.", "The record of the run cannot be read, so missing songs and warnings may not be shown."; yes | no |
| FR-009 shared swap list; `engine_swap_count` only where decided | ws_cli.cpp:2117 (`addEngineSwaps`, number); studio_album_export.cpp:1005 and studio_auto.cpp:482-485 (list only, number for best of n) | script `expect_number` :144-147 and `expect_no_text "engine_swap_count"` for the three studio replies; tier_gate; Passed | - | no |
| FR-010 good runs byte for byte as before | new fields added only when non-empty (autonomous_album.cpp:195, :200; ws_cli.cpp:2111) | script case `good` (fields absent, no warning) :174-175; track check "good: no notes" :105; tier_gate; Passed. No comparison of whole replies or songs with the program of before (T014 open) | - | yes: partial, only absence of new fields is checked |
| FR-011 command page and catalog | docs/cli/README.md:3957-3958; catalog rows studio_auto.cpp:1017-1018, :1119, :1164-1165; tests/resources/generated/reference/cli/command-catalog.md | governance.r6_studio_catalog_docs (generated-staleness,tier_fast,tier_gate; Passed); core.r6_studio_catalog_schema (tier_gate; Passed); governance.interface_index (Passed) | README rows name the refusal, `tracks_missing`, `missing_tracks`, `track_warnings`; staleness checked | no |
| SC-001 every named song exists | as FR-005 | track check `checkMissing`, `checkOthers`; tier_gate; Passed | - | no |
| SC-002 mistake reported first, same bytes | as FR-001/FR-003 | script `refusal` :102-113; tier_gate; Passed | as FR-002 | no |
| SC-003 four commands and panel report silent part; red before | as FR-008 | script, panel test; tier_gate; Passed. Red on the program of before: no log named (T017 open); the planted faults (big-gate-1223/work/plants/results.tsv, T016) are the nearest evidence | as FR-008 | yes: "fails on the program of before" has no recorded log |
| SC-004 good replies equal to before | as FR-010 | as FR-010; T014 open | - | yes: same as FR-010 |
| US1/AC1-AC4 | as FR-001..FR-004 | script :122-125; track check `checkApp` | as FR-002 | no |
| US2/AC1-AC2 | as FR-005/FR-006 | track check `checkMissing` | as FR-006 | no |
| US3/AC1-AC3, AC5-AC6 | as FR-008/FR-009 | script; panel test `enginesAreTold` | as FR-008 | no |
| US3/AC4 | as FR-010 | as FR-010 | - | (counted under FR-010) |
| Edge: empty text refused as brief, exit 4 `studio.parse.album_brief` | brief parse autonomous_album.cpp:257 -> studio_auto.cpp:936 | none: no test sends an empty text through `studio auto album` (checkApp passes an empty text to `runAlbumOnStore`, which takes the plan check path, not the brief parse); T003 open | "plan of track 'K' must be a non-empty MGL text"; no | yes: not tested |
| Edge: no part, every text bad, dry run | as FR-001 | script :124 (no_part), :123, :125 (--dry-run) | - | no |
| Edge: no track has a song, other stop reason, old brief song | autonomous_album.cpp:463, :507 | track check `checkOthers`, `checkMissing` | - | no |

## Gaps

1. FR-010: good runs are not compared byte for byte with the program of before; only the absence of the new fields is checked (T014 open).
2. SC-004: same as 1 (US3/AC4 too).
3. SC-003: no recorded red run of the new tests on the program of before (T017 open); planted faults are the only evidence.
4. Edge case: an empty song text in `studio auto album` (exit 4, `studio.parse.album_brief`) has no test (T003 open).

All four gaps already have open tasks in tasks.md (T003, T014, T017), so no Convergence phase was appended. None touches money, consent,
lost work or wrong notes; gap 1 is about unchanged bytes of good runs.

## Earlier converge (author's, kept)

# Converge: MG-4262

By reading, on 2026-12-23, on branch feat/mg-4262-4278-together at 7bd3c24eca. "Met" means that the code does it and a named test asks for it. Gate 1 (336579c95f, 4,764 of 4,764 passed) has since run the named tests of this feature, all green (ticks in tasks.md); what is still open stands open in tasks.md with its reason.
 "Open" rows cannot be decided by reading.

Short names: `script` = tests/cli/studio/auto_album/album_names_real_songs.cmake (`cli.album_names_real_songs`); `track check` =
tests/r6/autonomy/album/album_missing_track_check.cpp (`core.r6_album_missing_track`); `panel test` = tests/gui/test_album_loop_panel.cpp
(`test_album_loop_panel`); `note check` = tests/core_standalone/note_warnings_check.cpp (`core.note_warnings`). Planted faults are the files
planted-4262-NAME.patch, kept outside the repository.

| Item | State | Where it is met | Test [planted fault] |
|---|---|---|---|
| FR-001 every text is compiled first | met | src/composer/autonomous_album.cpp:127 (`checkTrackPlans`), called at src/cli/studio/studio_auto.cpp:930 and src/composer/album_loop_view.cpp:83 | script :122-125 [texts-not-checked] |
| FR-002 refused, every bad track named, exit 5 | met | the same | script :99-125: exit code, code, track, line, message, "Nothing was written." |
| FR-003 nothing written, no provider | met | studio_auto.cpp:930 stands before the services are opened | script `refusal`: hash of the workspace file, branches, no album; track check `checkNoRequest` :84 |
| FR-004 command and app | met | studio_auto.cpp:930, album_loop_view.cpp:83 | script :122-125; track check `checkApp` :63 |
| FR-005 no song for a missing track, its place stays | met | autonomous_album.cpp:456-460 (saved album), :477-481 (reply) | track check `checkMissing` :98 [missing-track-named] |
| FR-006 `tracks_missing`, another stop reason stays | met | autonomous_album.cpp:486; warning line from `notes()` :180 and following | track check `checkMissing` :98, `checkOthers` :130 |
| FR-007 the other songs stay | met | autonomous_album.cpp:463-467 | track check `checkMissing`: hash of the first song equals the one of the good run |
| FR-008 warnings of the final song, four commands | met | src/cli_ws/ws_cli.cpp:1807; src/cli/studio/studio_album_export.cpp:989; studio_auto.cpp:543; autonomous_album.cpp:120, :482 | script :156-200 [warnings-dropped] |
| FR-008 after a repair of some bars | met | src/orchestration/autonomy/autonomy_loop.cpp:62 (`renewNoteWarnings`), :908; `noteWarnings` in src/mgl/compiler.cpp | track check `checkRepairs` :167, `checkRenewed` :231 [old-warnings-after-repair]; note check |
| FR-008 the panel and album-status | met | src/composer/album_loop_view.cpp:62-77; src/gui/album_loop_panel.cpp:57-60, :93, :221-235, :255-256 | panel test `enginesAreTold` :311, `missingTrackIsNamed` :357, `unreadableRecordIsTold` :400 [view-silent, panel-silent, panel-raw-word] |
| FR-009 the shared list, the number only where decided | met | ws_cli.cpp:1816 (list and number); studio_album_export.cpp:992, autonomous_album.cpp:208, studio_auto.cpp `addSwaps` (list only, except best of n) | script `expect_number` :143 and the three `expect_no_text "engine_swap_count"` :182, :187, :193 |
| FR-010 good runs keep their bytes | **open** | the new fields are added only when there is something to say | script, case `good`, and track check `checkMissing` "good: no new field" show that the fields are absent; the comparison of the whole replies is T014 |
| FR-011 page and catalog | met for the page, **open** for the generated files | docs/cli/README.md, rows `studio auto album`, `studio auto album-status`, `album add-track`; studio_auto.cpp:966-967, :1067, :1108-1109 | the catalog tests, after the generated files are renewed (T015) |
| SC-001 every named song exists | met | as FR-005 | track check `checkMissing`, `checkOthers` |
| SC-002 reported first, same bytes | met | as FR-001, FR-003 | script `refusal` |
| SC-003 four commands and the panel tell it, red before | met; green run open | as FR-008 | script, panel test. The program of before gives 49 failures in the script (red log of 2026-12-23) |
| SC-004 good replies and songs equal to before | **open** | as FR-010 | T014 |
| US1/AC1, US1/AC2, US1/AC3 | met | as FR-001 to FR-003 | script :122, :123 |
| US1/AC4 | met | as FR-004 | track check `checkApp` |
| US2/AC1, US2/AC2 | met, on the album run itself | as FR-005, FR-006 | track check `checkMissing`; why not through the command: T020 |
| US3/AC1 to US3/AC3 | met | as FR-008, FR-009 | script :156-200, cases `silent` and `swapped` |
| US3/AC4 | **open** | as FR-010 | script, case `good`; T014 |
| US3/AC5, US3/AC6 | met | as FR-008, the panel | panel test `enginesAreTold` |
| Edge cases: no part, every text bad, dry run | met | as FR-001 | script :123, :124, :125; empty text: track check `checkApp` |
| Edge cases: no track has a song; another stop reason; older song in the brief | met | autonomous_album.cpp:457-460, :486 | track check `checkOthers`, `checkMissing` |
| Edge cases: a repair takes a warning away or brings one | met | as FR-008 after a repair | track check `checkRepairs`, `checkRenewed` |
| Ledger AC-1 | met | FR-001 to FR-003 | [texts-not-checked] |
| Ledger AC-2 | met | FR-005 to FR-007 | [missing-track-named] |
| Ledger AC-3 | **open** | FR-010 | T014 |
| Ledger AC-4 | met | FR-008 | [warnings-dropped] |

## Gaps

- No build, no test, no planted fault was run on this branch (T017, T026, T027).
- No planted fault for the sentence about a record that cannot be read, and none for the swaps that a repair writes over. Each has a direct test
  (`unreadableRecordIsTold`; `checkRepairs`).
- `studio auto run` with a bad text ends with exit 0 and the outcome `plan_malformed`. That is outside this feature; the reader put it on the backlog.
