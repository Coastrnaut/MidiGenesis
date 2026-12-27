# Outside converge: MG-4128

- Date: 2026-12-24
- Commit: 8d6b3e0d23
- Batch: groups-1378-g3 (decision 446, dialogue A, A3; group-brief 5b)
- Reader: outside converge sub-reader (built none of this group)
- Outcome: **converged**

Tests: names and labels from ctest-8d6b-names.tsv; results from join-r1-product.log (product guards, slot-5 at 8d6b3e0d23).

Entry points: studio window opening a song folder (StudioDocument::projectOpened -> MainWindow::announceSongProvider,
src/gui/mainwindow.cpp:163, :3142-3148 -> composer::songProviderNotice for the active branch); File > Import archive
(MainWindow::importArchive :3129-3138, read-only from the new folder); command line `midigenesis-ws info` and `restore`
(src/cli_ws/ws_cli.cpp:304/:337/:369 and :933/:978/:988, text line and JSON `recorded_provider`).

| Item | (a) Product caller | (b) Gate test, labels, result | (c) Promise text checked |
|---|---|---|---|
| FR-001 read the branch's recorded choice | mainwindow.cpp:3148 | backlog.mg_4128.ac01_studio_open_names_provider, backlog.mg_4128.fr001_draft_names_provider (tier_gate) Passed | - |
| FR-002 notice names kind, address, model, action | announceSongProvider (studio2 notice key song.provider) | ac01 Passed | message checked |
| FR-003 song opens anyway | open is not blocked | ac01, backlog.mg_4128.ac04_damaged_choice_opens Passed | - |
| FR-004 no contact, no setting change | read-only service read | ac01 / ac02_import Passed (MockHttpServer connections == 0, T015) | - |
| FR-005 import message says the same | mainwindow.cpp:3137-3138 | backlog.mg_4128.ac02_import_names_provider Passed | checked |
| FR-006 info/restore name it, text + JSON | ws_cli.cpp:337/369, :978/988 | backlog.mg_4128.ac02_command_line_names_provider (tier_gate) Passed | `provider` line and `recorded_provider` checked |
| FR-007 damaged choice named unreadable with code | songProviderNotice unreadable state | ac04_damaged_choice_opens, backlog.mg_4128.ac04_damaged_choice_imported Passed | code composer.provider.json checked, stored text absent |
| FR-008 no refusal repeats recorded text | src/ai/provider/provider_profile.cpp (T003) | backlog.mg_4128.ac05_no_key_like_text (tier_gate) Passed | checked |
| FR-009 one song per window | document attach | backlog.mg_4128.fr009_one_song_per_window Passed | - |
| SC-001..SC-004 | as above | the 8 backlog.mg_4128.* tests Passed; test_song_provider_notice (tier_gate) Passed | - |
| SC-005 planted builds caught | process evidence (T013/T018 logs) | - | - |

Note: the plan's test names core.song_provider_notice and test_mg4128_song_provider_cli are registered as
backlog.mg_4128.ac05_no_key_like_text (tests/privacy_provider.cmake:322) and backlog.mg_4128.ac02_command_line_names_provider
(tests/cli/CMakeLists.txt:2205). Privacy: reading the choice contacts nothing (0 connections asserted); notices never
echo stored kind text. No gap.

---

## Earlier converge in this folder (kept as written; not relied on)

# Convergence: MG-4128 a song names a provider that is not set up here

Run 2026-12-23 on fix/studio-faults-2 at 44b96a8f58 (FR-009 reworded the same day by the lead's decision). Logs in
C:/GIT/MidiGenesis-tmp/spec6-logs/studio-faults-2/: sf2-clean.log (18 of 18), sf2-quick.log (the quickstart regex, 17 of 17), sf2-verbose.log (slot names),
sf2-plant1.log, sf2-plant2.log, sf2-plant3.log (planted faults, each reverted afterwards).

| Item | Where it is met | Test (backlog.mg_4128.* unless named) | Gap |
|---|---|---|---|
| FR-001 read the shown branch's choice | src/gui/mainwindow.cpp:148 (projectOpened), :2509-2516 announceSongProvider, active branch | ac01_studio_open_names_provider | none |
| FR-002 notice names kind, address, model, id, action | src/composer/quickstart.cpp:329-362; mainwindow.cpp:2521-2530 (key song.provider) | ac01 (namesProvider on the notice and banner); core.song_provider_notice | none |
| FR-003 the song opens as usual | announceSongProvider runs after the open and never refuses it | ac01, ac04 (tracks shown) | none |
| FR-004 no contact, no setting changed | the reader reads the song's drafts only | ac01 and ac02_import: MockHttpServer connections 0 (test_song_provider_notice.cpp:122, :158), provider settings unchanged | none |
| FR-005 import message | mainwindow.cpp:2496-2506 importArchive | ac02_import_names_provider | none |
| FR-006 info and restore, text and JSON | src/cli_ws/ws_cli.cpp:306, :338 (info), :844, :854 (restore) | ac02_command_line_names_provider (infoAndRestoreNameProvider) | none |
| FR-007 damaged choice named by code, never its text | quickstart.cpp (unreadable state) | ac04_damaged_choice_opens (studio open), damagedAndAbsent (info); core check | none: ac04_damaged_choice_imported (T016, sf2-t016.log) |
| FR-008 no recorded text in refusals | src/ai/provider/provider_profile.cpp:221 (no kind text) | ac05_no_key_like_text (song_provider_notice_check.cpp:117) | none |
| FR-009 one song folder per window; the notice stays | document.cpp attach refuses doc.ws.attached | fr009_one_song_per_window (oneSongPerWindow) | none; see the note below |
| US1/AC1 notice and music | as FR-001, FR-002 | ac01 | none |
| US1/AC2 no connection, settings unchanged | as FR-004 | ac01 | none |
| US1/AC3 set up or offline: no notice | quickstart.cpp states set_up and none; mainwindow.cpp:2517 returns without a notice | core.song_provider_notice (set_up, none, offline); the window by reading | none (the window part by reading) |
| US1/AC4 a build that does not read the choice fails | | planted-4128-no-read: ac01, ac04, fr009 fail (sf2-plant1.log) | none |
| US2/AC1 import names the provider | as FR-005 | ac02_import | none |
| US2/AC2 info and restore name it | as FR-006 | ac02_command_line | none |
| US3/AC1 damaged: told, song opens (opened, imported, command line) | as FR-007 | ac04, damagedAndAbsent | none (imported: ac04_damaged_choice_imported) |
| US3/AC2 key-like kind text never repeated | as FR-008 | ac05 | none |
| SC-001 3 of 3 places name the provider | | ac01, ac02_import, ac02_command_line | none |
| SC-002 0 connections, 0 setting changes | | ac01 and ac02_import (connections 0); planted-4128-contact gives 1 (sf2-plant2.log) | none |
| SC-003 damaged choice named in 3 of 3 places | | studio open and command line | none: 3 of 3 with ac04_damaged_choice_imported (T016) |
| SC-004 0 refusals with planted key-like text | | ac05; planted-4128-raw-kind fails it (sf2-plant2.log) | none |
| SC-005 both planted builds caught | | planted-4128-no-read (sf2-plant1.log), planted-4128-raw-kind (sf2-plant2.log) | none |

Planted faults on this branch: 12 patches, 11 caught: 4127-no-kept-notes, 4127-no-scope-emit,
4127-force, 4128-no-read, 4128-raw-kind, 4128-contact, 4128-no-notice, 4186-fetch, 4186-buttons-enabled,
4186-restore and 4186-old-stop.

The line that removes the notice: MainWindow::announceSongProvider resolves song.provider when the opened song needs
no notice (`hub->center().resolve("song.provider")`, mainwindow.cpp:2518). It is a safety net without a test, since a
window belongs to one song folder and a second open is refused (FR-009). For this reason planted-4128-keep, which
removes that line, is not caught, and it is not counted among the caught plants (11 of 12). If MG-4349 or a later id
lets a window change songs, the case comes back and must be tested there.

Note (reader W, 2026-12-23): the safety line of FR-009 is `hub->center().resolve("song.provider")` in MainWindow::announceSongProvider (src/gui/mainwindow.cpp); planted-4128-keep removes it and is not caught. The README info and restore rows name the `provider` line and `recorded_provider` (T017). The notice that does not react to a change of the provider settings is MG-4385.
