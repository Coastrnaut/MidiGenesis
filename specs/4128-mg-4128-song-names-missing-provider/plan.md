# Implementation Plan: MG-4128 Opening or importing a song names its recorded provider

**Branch**: `fix/studio-faults` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

One Qt-free reader turns a song's stored provider choice into a notice (nothing, set up, missing, recorded, unreadable)
with a plain message. The studio calls it when a song opens and after an archive import; `midigenesis_ws info` and
`restore` call it without a registry. The unknown-kind refusal stops repeating the raw kind text. About 2.5 h with tests.

## Technical Context

**Language**: C++20. **Core**: `mg::composer` (src/composer/quickstart.cpp, mg_core, Qt-free). **Studio**:
src/gui/mainwindow.cpp (`MainWindow`, studio2 notifications through `StudioShell::notifications()`). **Command line**:
src/cli_ws/ws_cli.cpp (`cmdInfo`, `cmdRestore`). **Profiles**: src/ai/provider/provider_profile.cpp.
**Testing**: a Qt-free core check (mg_core_tests), the studio window offscreen (mg_studio_tests, tests/gui), and the
command line in process through `mg::wscli::run` (mg_qt_tests, links mg_ws_cli).

## Code facts (fb5dd0b012)

- include/midigenesis/composer/quickstart.h:29 `kProviderDraftKey = "composer.provider"`; quickstart.cpp:226
  `parseProviderChoice` (codes composer.provider.json / schema / reference); :212 `resolveProvider`.
- provider_profile.cpp:220 refusal "unknown provider kind '<text>'"; :284 `describeMissingProfile` (the MG-483 wording).
- workspace/plan_bridge.h:96 `latestDrafts(service, branch)`; `DraftBundle::get(key)`.
- mainwindow.cpp:145 `build()`, then :177 the startup attach; :2494 `importArchive` returns the message;
  mainwindow.h:158 `providerProfiles()`; studio2 `shell_->notifications()->center().post(Notice)`.
- ws_cli.cpp:269 `cmdInfo`, :738 `cmdRestore` (text and `--json`).
- Not touched: ai_connection.cpp and song_session_workspace.cpp (slot 7), src/ai/factory, the usage reader.

## Design

1. quickstart.h/.cpp: `enum class SongProviderState { None, SetUp, Missing, Recorded, Unreadable }`, `struct
   SongProviderNotice { state; optional<ProfileReference> reference; std::string code; std::string message; }`,
   `songProviderStateName`, `songProviderNotice(const std::optional<std::string>& stored, const ProviderProfileRegistry*
   reg)` (reg nullptr = the caller cannot see this computer's profiles), an overload reading `latestDrafts(svc, branch)`,
   and `songProviderNoticeJson`. Offline or no choice -> None. Messages: Missing = describeMissingProfile + " The song
   opens as usual; nothing was contacted and the connected provider is unchanged."; Recorded = "Recorded provider: <kind>
   at <origin>, model <model> (<id>). This command does not read this computer's provider settings; the studio says
   when it is not set up here."; Unreadable = "The song's recorded provider choice cannot be read (<code>). The song
   opens as usual; nothing was contacted. Choose a provider for the song's roles again." (code only).
2. provider_profile.cpp:220: "unknown provider kind (a provider profile is offline, local-compatible or claude)".
3. MainWindow::announceSongProvider(): only with a song folder; reads the active branch, or main when that one has no recorded choice; Missing/Unreadable -> post a
   Warning notice (key `song.provider`, source Provider) when the studio2 hub exists, and statusBar message; else resolve
   the key. Connected to `projectOpened` right after `build()` (so the startup open is covered).
4. MainWindow::importArchive: after a success message, open the new folder's store read-only, read `main`, append the
   notice message when not None.
5. ws_cli: `info` prints `provider  <message>` and JSON `recorded_provider`; `restore` the same after the open report.

## Constitution Check

- Principle II/III: the core reader has no Qt and no network; nothing is contacted (FR-004). PASS.
- Logs and messages never contain secrets: FR-008 and the code-only unreadable message. PASS.
- Replay: nothing stored or changed; old songs without a choice say nothing. PASS.
- MGL schema/grammar unchanged. PASS.

## Project Structure

```text
include/midigenesis/composer/quickstart.h  src/composer/quickstart.cpp  src/ai/provider/provider_profile.cpp
src/gui/mainwindow.h  src/gui/mainwindow.cpp  src/cli_ws/ws_cli.cpp
tests/core_standalone/song_provider_notice_check.cpp (+ tests/composer.cmake or the file's own cmake)
tests/gui/test_song_provider_notice.cpp  tests/cli/ws/test_mg4128_song_provider_cli.cpp  tests/qt/CMakeLists.txt  tests/cli/CMakeLists.txt
```

## Notes moved from spec.md (reader ae11, 2026-12-23)

- FR-009 is proved by backlog.mg_4128.fr009_one_song_per_window. The line that clears the notice when the opened song needs
  none (`hub->center().resolve("song.provider")` in MainWindow::announceSongProvider, src/gui/mainwindow.cpp) is a safety
  line without a test; planted-4128-keep, which removes it, is not caught and is not counted among the caught plants
  (11 of 12; converge.md). If MG-4349 or a later id lets a window change songs, that case must be tested there.
