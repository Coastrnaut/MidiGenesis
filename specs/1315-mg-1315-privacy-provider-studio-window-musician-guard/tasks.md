# Tasks: Synchronised-folder warning on open, once per song (MG-1315)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/synced-open-notice.md, quickstart.md

**Targeted tests** (run through the test token after the final `git merge main`, with `QT_QPA_PLATFORM=offscreen`):

```text
^(backlog\.cap_0029\.|test_mg1315_synced_open_notice$|core\.composer_quickstart$|test_session_view_restore$|test_studio$)
```

New tests: `backlog.cap_0029.ac01_warn_project_synced_cloud_folder` (Qt-free program `synced_open_notice_check`),
`test_mg1315_synced_open_notice` (GUI, glob-registered). New CLI/MCP names: none.

## Phase 1: Setup

- [x] T001 (independent reader: yes, as overtaken, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB2.md, sha256 0a2ccb7c42, read at cd0451833d: a read before the build; the build is there) Re-read the plan's "Shared with" line and `git diff main...` of src/gui/mainwindow.cpp before editing; keep this feature's hunks to one member, one private slot and two lines after the studio shell is created (mainwindow.cpp:777)

## Phase 2: Foundational (Qt-free)

- [x] T002 Add `enum class LocationRiskKind { SyncFolder, NetworkShare }`, `struct LocationRisk { kind; name; code; }` and `std::optional<LocationRisk> locationRisk(std::string_view path)` to include/midigenesis/composer/quickstart.h (near `LocationCheck`, :49-68); codes are the existing `composer.location.sync_folder` and `composer.location.network_share`
- [x] T003 Implement `locationRisk` in src/composer/quickstart.cpp on the existing anonymous `components` and `syncFolderName` (:70) helpers: the first whole component matching the sync list (case-insensitive) wins, else a path starting with two separators is a network share, else nothing; make `checkLocation` (:140) take its sync and share warnings from it with message texts byte-identical to today
- [x] T004 [P] Create include/midigenesis/shell/synced_open_notice.h and src/shell/synced_open_notice.cpp: `normalisedSongPath` (separators to `/`, trailing separators removed, ASCII lower case only when `platform::kWindows`, no file-system calls), `syncedOpenNoticeText(const composer::LocationRisk&)` (research R5 wording, naming "Export Portable Archive..." without `&`; the way back in is not named, spec Assumptions), and `class SyncedOpenNotices { std::optional<Notice> onOpened(std::string_view path, bool isWorkspace); std::size_t warnedCount() const; }` returning a Notice with `severity = Warning`, `source = Save`, `key = "location:" + normalised path`, one action `{exportArchive, "Export Portable Archive..."}`, `count = 1`; nothing when `!isWorkspace`, no risk, or already warned (data-model.md)

## Phase 3: User Story 1 - Warned once when opening a song kept in a synchronised folder (P1)

**Goal**: one notice per song per session with usable export guidance. **Independent test**: the two new tests.

- [x] T005 [P] [US1] Write tests/core_standalone/synced_open_notice_check.cpp (prints `synced_open_notice_check: OK`): planted paths `<tmp>/OneDrive/Songs/A`, the same with `\`, trailing `/` and other case (Windows), `<tmp>/Dropbox/B`, `<tmp>/Local/C`, `\\server\share\D`, `<tmp>/MyDropboxIdeas/E`, a `.mgproj` path with `isWorkspace = false`; A, A-variants, B gives 2 notices, C, E and the classic path give 0, D names the network share, both texts name the File menu label "Export Portable Archive..."; a planted tracker that returns a notice on every open gives 3 for A, A, B and the check reports it as rejected; a fresh `SyncedOpenNotices` (a new session) gives 1 notice for A again; `checkLocation` warnings for the same parents are unchanged (FR-001..006, SC-001..004)
- [x] T006 [US1] Register it in tests/privacy_provider.cmake: `mg_test_program(mg_core_tests synced_open_notice_check core_standalone/synced_open_notice_check.cpp)`, `target_link_libraries(synced_open_notice_check PRIVATE mg_core)`, `mg_apply_flags(synced_open_notice_check)`, `add_test(NAME backlog.cap_0029.ac01_warn_project_synced_cloud_folder COMMAND mg_core_tests synced_open_notice_check)`, `PASS_REGULAR_EXPRESSION "synced_open_notice_check: OK" TIMEOUT 300`
- [x] T007 (gate 38, run 20261231T112840Z at 61ca852466: test_mg1315_synced_open_notice Passed; independent reader: yes, src/gui/studio_shell.cpp:464-465, :2816-2822, read at 61ca852466, C:/GIT/MidiGenesis-tmp/closeout/reads-night-2-fixed-g38.md, sha256 79f3ca3148, section 34.2) [US1] (opened again 2026-12-31: the reading and the log were of cd0451833d; the product changed after that at d891709160: the studio now also hands over the place of a classic file, `noticeSyncedLocation` in src/gui/studio_shell.cpp. It closes from a log of gate 37 or later; C:/GIT/MidiGenesis-tmp/closeout/reads-night-2.md, sha256 c006fc11b3, section 13) (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB2.md, sha256 0a2ccb7c42, read at cd0451833d; note: done in the studio shell, src/gui/studio_shell.cpp, projectOpened to noticeSyncedLocation, not in the main window, as research ruled) In src/gui/mainwindow.h add a `mg::shell::SyncedOpenNotices syncedOpen_` member and a private slot `noticeSyncedLocation()`; in src/gui/mainwindow.cpp implement it (`onOpened(place, folder)`: an attached song hands over its `workspaceFolder()` and `true`, a classic file its own path and `false`, which never gives a notice) and post the notice to `findChild<NotificationHub*>()->center()`, skipping the post when there is no hub, call it once right after the studio shell is created (:777) and connect `StudioDocument::projectOpened` to it (FR-001..003, FR-007)
- [x] T008 [US1] In src/gui/notification_area.cpp `NotificationHub::runAction` (:71) add `exportArchive`: `w_->findChild<QAction*>("actionExportArchive")` and trigger it (no new MainWindow accessor) (its own dialog chooses the target; nothing is exported otherwise)
- [x] T009 (gate 38, run 20261231T112840Z at 61ca852466: test_mg1315_synced_open_notice Passed; independent reader: yes, each case, read at 61ca852466; the planted fault named here has a patch and was not run; C:/GIT/MidiGenesis-tmp/closeout/reads-night-2-fixed-g38.md, sha256 79f3ca3148, section 34.2) [US1] Write tests/gui/test_mg1315_synced_open_notice.cpp (`MG_QTEST_MAIN(test_mg1315_synced_open_notice, ...)`): offscreen studio windows, each opening one song folder, as File > Open song folder does; the song folders lie under a QTemporaryDir in folders named `OneDrive` and `Dropbox` and a plain one. A gives one notice with key prefix `location:` and count 1; the plain one gives none; A opened again gives none; B gives its own. The notice text contains the File menu text of `actionExportArchive` with `&` removed, and running the notice action triggers that action (its `triggered` signal is observed). A classic `.mgproj` saved under the planted `OneDrive` folder and opened with `openProject` gives none, although `projectOpened` is sent; planted fault for this case: the studio shell passes every document as a song folder (planted-1315-classic-file-warned.patch in C:/GIT/MidiGenesis-tmp/spec-handover)

## Phase 4: Polish

- [x] T010 [P] Re-run `cmake --preset windows-msvc-ninja` (new shell source) and build Release through the build token
- [x] T011 (ticked 2026-12-31: gate 38, run 20261231T112840Z at 61ca852466, C:/GIT/MidiGenesis-tmp/evidence-backup-g38/test-product.log, sha256 29e855712c: backlog.cap_0029.ac01_warn_project_synced_cloud_folder no. 6300, test_mg1315_synced_open_notice no. 1916, core.composer_quickstart no. 6027, test_session_view_restore no. 2107, test_studio no. 2126 Passed, after d891709160; C:/GIT/MidiGenesis-tmp/closeout/reads-low-9-fixed.md, sha256 4f17cb94c5, independent reader, read at 71f2c8ef5f, section 2) (opened again 2026-12-31: the reading and the log were of cd0451833d; the product changed after that at d891709160: the studio now also hands over the place of a classic file, `noticeSyncedLocation` in src/gui/studio_shell.cpp. It closes from a log of gate 37 or later; C:/GIT/MidiGenesis-tmp/closeout/reads-night-2.md, sha256 c006fc11b3, section 13) (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB2.md, sha256 0a2ccb7c42, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: nos. 6274, 6002, 1904 Passed) Run the targeted regex above after the final `git merge main`; `core.composer_quickstart` must pass unchanged

## Dependencies

T002 → T003 → T004 → T005/T006; T004 → T007 → T008 → T009; T010 before T011.

## Parallel

T004 and T005 are different files once T002 is in; T008 and T005 can run side by side.

## Implementation strategy

One story; MVP is the whole feature (Qt-free check first, then the window wiring).

As built (2026-12-31, branch fix/night-small-1), for the reader of T009: the test is
tests/gui/test_mg1315_synced_open_notice.cpp; its case classicFileNotWarned opens a classic `.mgproj` from the planted
`OneDrive` folder. The notice names only the export action. Research asked on 2026-12-25 to take the import counterpart out of
the Assumptions, so no test looks for the text of `actionImportArchive` in it; plan.md, research.md R5, T004, T005 and T009
say the same since 2026-12-30. Compiled for syntax only; not built or run yet.
