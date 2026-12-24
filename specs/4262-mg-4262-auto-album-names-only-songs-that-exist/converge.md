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
