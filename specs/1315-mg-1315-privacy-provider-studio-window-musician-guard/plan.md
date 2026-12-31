# Implementation Plan: Synchronised-folder warning on open, once per song (MG-1315)

**Branch**: `feat/spec-ahead-1` (spec ahead; a build agent implements later) | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

The new-song location check already knows synchronised folders and network shares (`syncFolderName`, an anonymous
helper in src/composer/quickstart.cpp:70; the share prefix test in `checkLocation`, :144; warnings
`composer.location.sync_folder` and `composer.location.network_share`, :185-191). Opening a song warns about nothing.
Every attach of a song workspace (the start screen's recent list, src/gui/start_screen.cpp:298; the startup workspace
folder, src/gui/mainwindow.cpp:175; the new-song wizards, quick_start_wizard.cpp:306 and ai_new_song_window.cpp:115)
goes through `StudioDocument::attachWorkspace` (src/gui/document.cpp:806), which emits `projectOpened()` (MG-404,
document.cpp:1161) only after a successful attach; `StudioDocument::workspaceFolder()` (document.h:334) names the folder.
`MainWindow::openProject` (mainwindow.cpp:1510; File > Open :805 and the library :2284) loads classic `.mgproj` files
only, which are out of scope.

Plan:

1. Qt-free, in the composer quick-start module: `composer::locationRisk(std::string_view path)` returns the first risk of
   a path (`sync_folder` with the component's name, or `network_share`), built on the same `components` and
   `syncFolderName` helpers; `checkLocation` keeps its warning texts byte for byte and reads them through it (FR-005).
2. Qt-free, in the shell layer: new `shell::SyncedOpenNotices` (include/midigenesis/shell/synced_open_notice.h,
   src/shell/synced_open_notice.cpp). `onOpened(path, isWorkspace)` returns a `shell::Notice` (Warning, source Save, key
   `location:<normalised path>`, one action `exportArchive` "Export Portable Archive...") the first time a workspace with
   a risk is opened in the session, and nothing afterwards for the same normalised path; classic projects return
   nothing. `syncedOpenNoticeText(risk)` builds the text naming the place and the File menu action.
3. Studio window: `MainWindow` owns one `SyncedOpenNotices` and a private slot `noticeSyncedLocation()` that passes
   `workspaceFolder()` and `true` for an attached song, or the file's own path and `false` for a classic file (which never gives a
   notice), and posts the returned notice to the `NotificationHub` center.
   The notice hub is created with the studio shell (studio_shell.cpp:436, after the startup attach at mainwindow.cpp:175
   and the shell at :777), so right after the shell is made `MainWindow` calls the slot once (covers the startup
   folder) and connects `projectOpened` to it (covers every later attach). `NotificationHub::runAction`
   (src/gui/notification_area.cpp:71) gains `exportArchive`, which triggers the existing `actionExportArchive`
   (mainwindow.cpp:894).

## Technical Context

**Language/Version**: C++20 (MSVC primary; GCC/Clang dev builds)
**Primary Dependencies**: mg_core composer (src/composer/quickstart.cpp, include/midigenesis/composer/quickstart.h), mg_core
shell (include/midigenesis/shell/notifications.h `Notice`, `NoticeAction`, `NotificationCenter`), mg_gui (MainWindow,
NotificationHub)
**Storage**: none (the warned-songs memory is in memory, one session)
**Testing**: Qt-free program `synced_open_notice_check` (tests/core_standalone/synced_open_notice_check.cpp) registered in
tests/privacy_provider.cmake as `backlog.cap_0029.ac01_warn_project_synced_cloud_folder`; GUI test tests/gui/test_mg1315_synced_open_notice.cpp
(glob-registered by tests/qt/CMakeLists.txt:521 as `test_mg1315_synced_open_notice`); regression `core.composer_quickstart`
(tests/composer.cmake:14-18), `test_session_view_restore`, `test_studio`
**Target Platform**: Windows x64 of record; Linux/macOS dev builds (share prefixes are Windows rules; POSIX paths only match
sync components)
**Project Type**: desktop app with a Qt-free core
**Performance Goals**: one path scan per open
**Constraints**: mg_core Qt-free; no OS sync-client query; no network; open never blocked; nothing stored
**Scale/Scope**: about 40 lines in composer, 80 in shell, 20 in gui; two test programs

## Constitution Check

- I/II Qt-free core: detection and the notice decision live in mg_core (composer, shell); only posting is in mg_gui. PASS
- III Offline default: no network, nothing sent. PASS
- V Proportionate verification: one Qt-free check with a planted every-open tracker, one GUI test. PASS
- Song kinds: song workspaces only; classic `.mgproj` not covered; no lock is changed (region locks of classic projects
  stay as before MG-3928). PASS

Post-design re-check: PASS.

## Project Structure

### Documentation (this feature)

```text
specs/1315-mg-1315-privacy-provider-studio-window-musician-guard/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md  tasks.md
├── contracts/synced-open-notice.md
└── checklists/requirements.md, checklists/<domain>.md
```

### Source Code (repository root)

```text
include/midigenesis/composer/quickstart.h      # LocationRisk, locationRisk(path)
src/composer/quickstart.cpp                    # locationRisk; checkLocation reads it (texts unchanged)
include/midigenesis/shell/synced_open_notice.h # new: SyncedOpenNotices, syncedOpenNoticeText, normalisedSongPath
src/shell/synced_open_notice.cpp               # new
src/gui/mainwindow.h, src/gui/mainwindow.cpp   # member SyncedOpenNotices; slot on projectOpened, one call after the shell is made
src/gui/notification_area.cpp                  # runAction("exportArchive") triggers actionExportArchive
tests/core_standalone/synced_open_notice_check.cpp
tests/gui/test_mg1315_synced_open_notice.cpp
tests/privacy_provider.cmake                   # registration of the Qt-free check
```

**Structure Decision**: mg_core sources are globbed per module, so the new shell file needs only a re-run of
`cmake --preset`.

**Shared with**: src/gui/mainwindow.cpp is also edited by slot 8 (feat/r7-g115-studio-window: MG-2522 roll refusal
announcement, MG-2557 focus ring) and by batch P (integ/w1-batch-p: the same MG-2522 lines); this plan adds one member, one slot and
two lines after the shell is created (:777), disjoint from their hunks. src/gui/notification_area.cpp is not touched by slot
8 or batch P; src/gui/studio_shell.cpp (where the hub is made, edited by slot 8) is not touched. tests/privacy_provider.cmake (append-only rows, every privacy/provider helper). No function, test or notice
key name of slot 8, batch P or the other R7-G025 ids (MG-1316..1318, MG-1339) is reused.

## Splits

None needed (the studio window is this group's own artifact).

## Complexity Tracking

None.
