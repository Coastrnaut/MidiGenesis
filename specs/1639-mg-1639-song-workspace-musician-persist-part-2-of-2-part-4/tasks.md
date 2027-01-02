# Tasks: A moved portable archive opens offline with every linked asset (MG-1639)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/imported-assets.md
**Feature test regex**: `^backlog\.cap_0229\.ac04_` (QtTest `test_moved_archive_assets`, registered as
`backlog.cap_0229.ac04_moved_archive_opens_offline`). Reruns: `^test_workspace_archive_import$` and
`^core\.workspace_archive_import_standalone$`.
**Planted faults** (each must fail the test): (a) `listImportedAssets` resolves a name through the export-time source
path → `missing` after the source folder is deleted; (b) import skips the second asset → 1 of 2 present; (c) the listing
check ignores the hash → the edited asset reads `present`; (d) the import writes the source folder into the listing →
the no-path scan finds it.
**Split**: none; the person sees the list through MG-2461 AC-3.

## Phase 1: Setup

- [ ] T001 Re-read `include/midigenesis/workspace/archive.h` (ArchiveAsset, exportArchive), `archive_import.h` and the
  copy loop in `src/workspace/archive_import.cpp:225-252`, and `tests/workspace_qt/test_workspace_archive_import.cpp`
  (fixture style, `sqliteStoreOpener`); no changes.

## Phase 2: Foundational

- [x] T002 (log: closeout/logs-group-2/1639-2462-green-30ec261bfa.log, backlog.cap_0229.ac04_moved_archive_opens_offline, 30ec261bfa; read: reads-night-2.md section 28) Add to `include/midigenesis/workspace/archive_import.h`: `enum class ImportedAssetState { Present, Missing,
  Changed, Unreadable }`, `std::string_view importedAssetStateName(ImportedAssetState)` ("present" | "missing" | "changed" | "unreadable"),
  `struct ImportedAsset`, `struct ImportedAssetList` and `Result<ImportedAssetList> listImportedAssets(const std::string&
  songFolder)` exactly as data-model.md.

## Phase 3: User Story 1 - moved archive opens with every asset (P1)

- [x] T003 (log: closeout/logs-group-2/1639-2462-green-30ec261bfa.log, backlog.cap_0229.ac04_moved_archive_opens_offline, 30ec261bfa; read: reads-night-2.md section 28) [US1] Implement `listImportedAssets` in `src/workspace/archive_import.cpp`: read
  `songFolder/assets/LICENCES.json` (`kImportedAssetsFolder`, `kImportedLicencesFile`); absent → listing false, note
  "no asset listing was found in this song's folder"; not an array of objects with string name, licence, sha256, or a name failing
  `validArchiveAssetName` → unreadable true; for each entry hash `songFolder/assets/<name>` with `sha256File`
  (`core/project.h:43`): absent → Missing, not readable → Unreadable, symlink or hash differs → Changed, else Present. Read nothing else.
- [x] T004 (log: closeout/logs-group-2/1639-2462-green-30ec261bfa.log, backlog.cap_0229.ac04_moved_archive_opens_offline, 30ec261bfa; read: reads-night-2.md section 28) [US1] Write `tests/workspace_qt/test_moved_archive_assets.cpp` (QtTest, QTemporaryDir): folder A holds a
  real SQLite song (`SqliteWorkspaceStore::open`, `WorkspaceService::create`, 3 commits) and two asset files
  `render.wav` and `notes.txt`; `exportArchive` with both assets to `A/song.mgarchive`; move the archive to
  `B/Moved song.mgarchive` (B with a space and a non-ASCII letter); delete folder A entirely;
  `importArchiveAsNewWorkspace` into `C/received`; `listImportedAssets(C/received)` gives 2 entries, both Present, with
  the licences given at export; every file under `C/received` (database and listing) contains neither A's path (forward slashes,
  backslashes, backslashes doubled as in JSON) nor the two asset source paths; the imported song opens (`WorkspaceService::open`) and its head equals
  the source head's score hash recorded before deletion.

## Phase 4: User Story 2 - missing or changed asset is named (P2)

- [x] T005 (log: closeout/logs-group-2/1639-2462-green-30ec261bfa.log, backlog.cap_0229.ac04_moved_archive_opens_offline, 30ec261bfa; read: reads-night-2.md section 28) [US2] Extend the test: delete `C/received/assets/render.wav` and change a byte of `notes.txt` (same length), open a third asset so that nobody else can read it →
  `render.wav` Missing, `notes.txt` Changed, the third Unreadable; a folder without `assets/LICENCES.json` → listing false and empty; a
  listing holding `{"x":1}` → unreadable true and empty.
- [x] T006 (log: closeout/logs-group-2/1639-2462-green-30ec261bfa.log, backlog.cap_0229.ac04_moved_archive_opens_offline, 30ec261bfa; read: reads-night-2.md section 28) [US2] Register in `tests/workspace_saving.cmake` inside the existing `if(COMMAND mg_add_qtest AND TARGET
  mg_workspace_qt)` block after `test_workspace_archive_import`: `mg_add_qtest(mg_qt_tests test_moved_archive_assets
  workspace_qt/test_moved_archive_assets.cpp)`, `target_link_libraries(test_moved_archive_assets PRIVATE
  mg_workspace_qt)`, `add_test(NAME backlog.cap_0229.ac04_moved_archive_opens_offline COMMAND mg_qt_tests
  test_moved_archive_assets)`, `set_tests_properties(backlog.cap_0229.ac04_moved_archive_opens_offline PROPERTIES RUN_SERIAL TRUE TIMEOUT 300
  ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")`
  (the same environment `mg_add_qtest` gives its own test, `tests/qt/CMakeLists.txt:13-14`); also `RUN_SERIAL TRUE` on
  `test_moved_archive_assets`, like its neighbour.

## Phase 5: Polish

- [ ] T007 Re-configure, build `mg_qt_tests`, run `^backlog\.cap_0229\.ac04_` and the reruns; the planted faults (a)-(d) are patches of the product and run only on the
  owner's approval; run `^governance\.(interface_index|r6_test_honesty)$` (a QtTest driver
  needs no honesty-reasons entry unless the gate check asks for one).

## Dependencies

T001 → T002 → T003 → T004 → T005 → T006 → T007 (one test file; no [P] tasks).

## Implementation strategy

MVP is US1; US2 is in the same test and lands with it.
