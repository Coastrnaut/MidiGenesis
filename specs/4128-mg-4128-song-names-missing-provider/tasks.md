# Tasks: MG-4128 Opening or importing a song names its recorded provider

**Input**: [plan.md](plan.md), [spec.md](spec.md), [contracts/song-provider.md](contracts/song-provider.md)
**Tests**: required (each AC on the person's way, each with its planted fault).

## Phase 1: Setup

- [X] T001 Confirm G1 and G2 on fb5dd0b012 (no product caller of parseProviderChoice; provider_profile.cpp:220 repeats the kind text); recorded in spec.md.

## Phase 2: Foundational (one Qt-free reader)

- [X] T002 In include/midigenesis/composer/quickstart.h and src/composer/quickstart.cpp add `SongProviderState` (none | set_up | missing | recorded | unreadable), `songProviderStateName`, `SongProviderNotice`, `songProviderNotice(const std::optional<std::string>& stored, const ai::ProviderProfileRegistry* reg)`, the overload `songProviderNotice(ws::WorkspaceService&, std::string_view branch, const ai::ProviderProfileRegistry*)` and `songProviderNoticeJson`, with the three messages of plan.md Design 1 (unreadable: the code only, never the stored text).
- [X] T003 In src/ai/provider/provider_profile.cpp:220 drop the raw kind text from the profile.kind refusal (FR-008).
- [X] T004 [P] tests/core_standalone/song_provider_notice_check.cpp (core.song_provider_notice, tests/privacy_provider.cmake): none (no text, offline), set_up, missing (kind, origin, model, id and the action in the message), recorded (reg nullptr), unreadable for bad JSON, wrong schema and a bad reference (code only); a kind holding a made-up key-like string (built at run time from parts, never written whole in the file) appears in no refusal of referenceFromJson, referencesFromJson, parseProviderChoice and in no notice (planted: the raw kind text).

## Phase 3: User Story 1 - opening a song in the studio (P1)

- [X] T005 [US1] src/gui/mainwindow.h/.cpp: `announceSongProvider()`; connect `StudioDocument::projectOpened` right after `build()`; only with a song folder; active branch; missing or unreadable -> studio2 notice (key `song.provider`, Warning, source Provider, title per contract) and status line; otherwise resolve `song.provider`.
- [X] T006 [US1] tests/gui/test_song_provider_notice.cpp slot `opensAndNamesProvider`: a song folder made in a first window with the wizard's draft for a local-compatible provider at http://127.0.0.1:1 model `made-up-model`; a second window opens it: the banner names kind, address, model and the action, the song's track is there, the provider settings (`qt::loadProviderSettings`) and the profile registry JSON are equal before and after and no dialog is open, no notice for a set-up provider (second song) and the notice is resolved (FR-009). Planted: without T005 no notice appears.

## Phase 4: User Story 2 - archive import and command line (P1)

- [X] T007 [US2] src/gui/mainwindow.cpp `importArchive`: after success, read `main` of the new folder read-only and append the notice message (not for none).
- [X] T008 [US2] src/cli_ws/ws_cli.cpp `cmdInfo` and `cmdRestore`: text line `provider  <message>` and JSON key `recorded_provider` (null for none), exit codes unchanged.
- [X] T009 [US2] tests/gui/test_song_provider_notice.cpp slot `importNamesProvider`: export the song as an archive from the studio, import it: the message names the provider.
- [X] T010 [US2] tests/cli/ws/test_mg4128_song_provider_cli.cpp (mg_qt_tests, links mg_ws_cli): `mg::wscli::run` create, the draft written through the workspace service, `info` and `info --json`, `export --out x.mgarchive`, `restore x.mgarchive --into y`: each names kind, origin and model; exit 0.

## Phase 5: User Story 3 - damaged choice (P2)

- [X] T011 [US3] Same GUI test file, slot `damagedChoiceOpens`: the draft holds `{"schema":` (cut); the song opens, the banner names the code and the action, not the stored text. The CLI test also runs `info` on a damaged choice.

## Phase 6: Polish

- [X] T012 Register: backlog.mg_4128.ac01_studio_open_names_provider;opensAndNamesProvider, backlog.mg_4128.ac02_import_names_provider;importNamesProvider, backlog.mg_4128.ac04_damaged_choice_opens;damagedChoiceOpens in tests/qt/CMakeLists.txt; backlog.mg_4128.ac02_command_line_names_provider in tests/cli/CMakeLists.txt; backlog.mg_4128.ac05_no_key_like_text (core.song_provider_notice) in tests/privacy_provider.cmake. AC-3 is asserted inside ac01 and ac02.
- [X] T014 [US1] Recheck q-read-privacy 2026-12-22, FR-009 in one window: tests/gui/test_song_provider_notice.cpp slot `oneSongPerWindow`, registered as backlog.mg_4128.fr009_one_song_per_window. Finding on 9eae5685af: a window's document attaches one song folder at most (StudioDocument::attachImpl refuses `doc.ws.attached`, src/gui/document.cpp:1030, and nothing detaches), so projectOpened never follows an open song and the FR-009 case cannot be reached; the test asserts the refusal and that the shown song's notice stays. The resolve in announceSongProvider is defensive and the planted MG_PLANT_4128_KEEP is not caught on the person's way. FR-009 needs a reader's or the lead's decision (keep as defensive, or drop).
- [X] T013 After the gate: build `--target mg_core_tests mg_studio_tests mg_qt_tests midigenesis_ws`, run `^backlog\.mg_4128\.` and the quickstart regex; plant (a) skip the read in announceSongProvider, (b) the raw kind text, and record the failing tests. (done 2026-12-23 on 64b271354a: clean C:/GIT/MidiGenesis-tmp/spec6-logs/studio-faults-2/sf2-clean.log 18/18 and the quickstart regex C:/GIT/MidiGenesis-tmp/spec6-logs/studio-faults-2/sf2-quick.log 17/17; planted (a) planted-4128-no-read fails ac01_studio_open_names_provider, ac04_damaged_choice_opens, fr009_one_song_per_window (C:/GIT/MidiGenesis-tmp/spec6-logs/studio-faults-2/sf2-plant1.log), (b) planted-4128-raw-kind fails ac05_no_key_like_text at song_provider_notice_check.cpp:117 (C:/GIT/MidiGenesis-tmp/spec6-logs/studio-faults-2/sf2-plant2.log))

## Dependencies

T002-T003 before everything; T005/T007 (mainwindow.cpp) in order; T008 independent [P]; tests after their code.

## Phase 7: Convergence

- [X] T015 Assert 0 outbound connections while the studio opens and imports the song with a recorded provider (a connection counter or refusing network seam in tests/gui/test_song_provider_notice.cpp opensAndNamesProvider and importNamesProvider) per SC-002 (partial: unchanged provider settings and no question are asserted, connections are not) (done 2026-12-23: opensAndNamesProvider and importNamesProvider assert recorded.connections == 0 with mgtest::MockHttpServer, pass in C:/GIT/MidiGenesis-tmp/spec6-logs/studio-faults-2/sf2-verbose.log; planted-4128-contact gives connections 1, test_song_provider_notice.cpp:122 (C:/GIT/MidiGenesis-tmp/spec6-logs/studio-faults-2/sf2-plant2.log))

## Phase 8: Convergence

- [X] T016 tests/gui/test_song_provider_notice.cpp: a slot that exports a song whose recorded choice is damaged (`{"schema":` cut) as an archive and imports it in the studio: the import message names it as unreadable with its code (composer.provider.json) and the action, never the stored text, and the song is imported; register it as backlog.mg_4128.ac04_damaged_choice_imported in tests/qt/CMakeLists.txt, per SC-003 and US3/AC1 (partial) (done: passes, C:/GIT/MidiGenesis-tmp/spec6-logs/studio-faults-2/sf2-t016.log, 6 of 6; planted-4128-no-notice fails it, sf2-plant4.log)

## Phase 8: Reader W (2026-12-23, rechecks/read-w-studio.md)

- [X] T018 (run 2026-12-24, slot-2b at e184ec5595: backlog.mg_4128.fr001_draft_names_provider and the other 7 backlog.mg_4128 tests pass, group-logs/g3/test-green-1.log; planted-4128-draft-not-named turns namesProviderOnADraft red, spec-handover/4128-plants-run-2026-12-24/test-plantA.log) A song shown on a draft without a choice of its own names main's: src/composer/quickstart.cpp, tests/gui/test_song_provider_notice.cpp slot `namesProviderOnADraft` (backlog.mg_4128.fr001_draft_names_provider); the studio's notice in docs/guides/ai-composer.md; spec corrections of reader OO. Planted: C:/GIT/MidiGenesis-tmp/spec-handover/planted-4128-draft-not-named.patch
- [X] T017 (checked 2026-12-24 by reading at e184ec5595: docs/cli/README.md lines 3420, 3430, 4816 and 4826 name the `provider` line and `recorded_provider`; spec.md Assumptions name MG-4385; converge.md names the safety line; requirements.md counts FR-001..009; CHK005 and CHK018 carry the reader's text; governance.r6_cli_reference_complete and governance.r6_studio_cli_reference pass, group-logs/g3/test-gov-2.log) docs/cli/README.md: both `info` rows and both `restore` rows name the `provider` line and the JSON field `recorded_provider`; spec without internal names (the safety line named in converge.md); MG-4385 in Assumptions; CHK005 text; requirements counts FR-001..009; CHK018 public page (open), per FR-006 and FR-009
