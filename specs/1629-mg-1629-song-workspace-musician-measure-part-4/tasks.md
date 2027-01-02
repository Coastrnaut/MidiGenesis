# Tasks: MG-1629 archive size estimate before export

**CTest regex**: `^backlog\.cap_0227\.ac04_archive_size_estimate$`
**Area regex**: `^(backlog\.cap_0227|core\.workspace_archive|core\.archive_|cli\.studio|backlog\.r8_184|workspace\.)`

**Planted faults** (patches in closeout/plants-g3, not run without the owner's yes, decision 484):
- `planted-no-breakdown`: `parts` left empty -> "breakdown sums to the estimate" fails.
- `planted-refused-drafts-counted`: drafts that are only on this computer aren't left out -> fixture (c) counts the refused AI draft.
- `planted-asset-ignored`: attached files not counted -> the 2 MiB fixture misses the 25% bound and names no asset.
- `planted-dominant-any`: every part named dominant -> "at most three, each at least a fifth" fails.
- `planted-dry-run-writes`: the dry run calls `exportArchive` -> "0 files written" fails.

## Phase 1: Setup

- [x] T001 Merge main into the slot branch; re-run the configure preset (new mg_core files); build Release with the build token

## Phase 2: User Story 1 - Know the archive size before making it (P1)

**Independent test**: SQLite song, 6 versions, a 2 MiB attached file; `estimateArchive` then `exportArchive` with the
same request: within 25%, parts sum to the estimate, the asset is dominant first; the studio dry run reports
`archive_estimate` and writes nothing.

- [x] T002 [US1] include/midigenesis/workspace/archive_estimate.h (new): `ArchivePart{kind, text, bytes}`,
  `ArchiveEstimate{bytes, parts, dominant, compact}`, `kArchiveRecordsBaseBytes` (documented: calibrated from the
  archive of an empty song), `estimateArchive(StoreReader&, const ArchiveRequest&)` (errors ws.archive.asset,
  ws.store.*), `archiveEstimateJson`, `archiveEstimateText`; rules in the comment: parts largest first, ties by kind,
  sum == bytes; dominant = bytes*5 >= total, at most 3, else the largest
- [x] T003 [US1] src/workspace/archive_estimate.cpp (new): `measureStorage` + `storageConsumers`; every stored draft counts (kind "draft"),
  except those that are only on this computer (`localOnlyDrafts`), which are left out unless
  `request.localDrafts == ArchiveLocalDrafts::Included`; `renderHeads(reader).bytes()` when `request.renders` (kind
  "renders", text "Listening copies of each branch"); the attached files pass `checkArchiveAssets`, the export's own
  check, which gives the reason when one doesn't; per asset `fs::file_size` (kind "asset:<name>", text the name); part "records"
  ("Archive records") = base + content/16; `compact = request.compact`; JSON and text as in contracts/archive-estimate.md
- [x] T004 [US1] src/cli/studio/studio_album_export.cpp archive branch (436-458): build `request` before the dry-run
  branch; `inv.store->read()` then `ws::estimateArchive`; a failed estimate doesn't stop the export, its reason goes into the
  answer; keep the estimate; after `j` is built (483+)
  add `j["archive_estimate"]` for format archive only; manifest unchanged; schema text at 1340-1390 lists the optional
  property
- [x] T005 [US1] tests/workspace_qt/archive_estimate_check.cpp (new; header "MG-1629
  backlog.cap_0227.ac04_archive_size_estimate"): with `sqliteStoreOpener()` in a QTemporaryDir: (a) empty song:
  estimate within 25% of the written archive; (b) 6 versions plus a 2 MiB asset file: within 25%, `sum(parts) ==
  bytes`, `dominant[0] == "asset:cover-art.png"`, dominant size 1..3 and each `bytes*5 >= total` (or one part when
  none); (c) the same song with a checkpoint draft (`WorkspaceService::checkpoint(branch, reason, draft, ...)`,
  stored as kind "draft") and the default request: the draft is counted, and a refused AI draft, which is only on this computer, is
  counted only with `ArchiveLocalDrafts::Included`; a song of many saved drafts: the "draft" part is named first; (d) renders off: no
  "renders" part; (e) a missing asset file: `ws.archive.asset`; (g) `request.compact = true`: `compact_may_be_smaller == true`, and the
  compact archive written right after is at most 1.25 times the estimate; (f) through `mg::ws::run({"studio", "export",
  "--project", dir, "--format", "archive", "--out", out, "--dry-run", "--json"})`: `archive_estimate.bytes > 0`, parts
  present, `out` holds 0 files, version count unchanged; then the real export's `archive_estimate.bytes` within 25% of
  its `files[0].bytes`, and the written export manifest has no `archive_estimate` key (FR-005)
- [x] T006 [US1] tests/workspace_cli.cmake after line 22: `mg_test_program(mg_qt_tests archive_estimate_check
  workspace_qt/archive_estimate_check.cpp)`, link `mg_ws_cli mg_core mg_workspace_qt Qt6::Core`, `mg_apply_flags`,
  `add_test(NAME backlog.cap_0227.ac04_archive_size_estimate ...)`, PASS_REGULAR_EXPRESSION "archive_estimate_check: OK",
  TIMEOUT 300, the same ENVIRONMENT as workspace.rescue_procedure (QT_QPA_PLATFORM=offscreen)

## Phase 3: The studio window (FR-006)

- [x] T007 [US1] src/gui/document.{h,cpp} `archiveSizeText()`; src/gui/mainwindow.cpp File > Export Portable Archive: the
  sentence in the title of the save dialog; tests/gui/test_mg1629_archive_size.cpp: the title, and a song without an estimate

## Phase 4: Polish

- [x] T008 Calibrate `kArchiveRecordsBaseBytes` once from fixture (a) and document the measured value in the header
- [x] T009 Run the CTest regex and the area regex through the test token
- [x] T010 Report

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T006 -> T008 -> T009 -> T010. T007 waits on T003.

## Strategy

About 2.5 h. Estimate in Qt-free mg_core; only the test links the SQLite store. Offline; no provider calls or spend; no
metric rows; transcripts are not read. Song kinds: workspace songs.
