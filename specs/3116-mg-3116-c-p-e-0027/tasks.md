# Tasks: MG-3116 Restore a backup, edit one copy: the library list shows each place's counts

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/journey.md, quickstart.md
**Tests**: required. Offline, temporary folders, no provider.

Feature regex: `^backlog\.mg3116\.ac0[12]$`
Regression regex: `^backlog\.cap_0573\.|^backlog\.cap_0228\.ac07|^backlog\.cap_0232\.`
Planted: `planted-newest-everywhere` (in both slots).

## Phase 1: Setup

- [ ] T001 In tests/workspace_qt/test_ws_cli_library.cpp add anonymous-namespace helpers: `makeSong(dir, title, n)` (n commits on main through `mg::ws::openWorkspaceDirectory` + `WorkspaceService::create`, as tests/workspace_qt/test_ws_cli_backup.cpp:16-41), `addVersionAndBranch(dir)` (`openWorkspaceDirectory` + `WorkspaceService::open` + one `commit` on main and a second branch from it), `ownCounts(dir)` (versions = size of `history --json` "revisions", branches from the song itself), and `placesFromJson(listJson, id)` returning path -> (versions, branches) from the entry's `locations`

## Phase 2: User Story 1 - Two copies of one song show their own counts (P1)

- [ ] T002 [US1] Slot `editedOriginalShowsEachPlacesCounts`: song S under root A with 3 versions; `backup S --json`; `restore <backup> --into B/R --json`; assert `info --json` ids equal; first rebuild and list before any edit and expect both places at 3 versions (no-edit
  edge case); `addVersionAndBranch(S)`; `library rebuild --index F --root A --root B --json`; `library list --index F` (text) and `--json`; assert one entry for the id, state `ambiguous`, `otherPaths` exactly {S, R} (the backup under S/backups not a place), text contains `    copy: <S>  versions 4, branches 2` and `    copy: <R>  versions 3, branches 1`, and `placesFromJson` equals `ownCounts` for both folders
- [ ] T003 [US1] Planted case inside the same slot: copy the list JSON, set every `locations[]` entry's versions/branches to the newest copy's (S's) numbers, and in the printed text, and give each to the judgement that the program's list passed (`wrongCounts`); it must refuse them (`planted-newest-everywhere`). The same with only the newest copy's branch count (`planted-newest-branches`). A list that the program itself prints wrongly: `planted-3116-newest-counts-in-list.patch` in C:/GIT/MidiGenesis-tmp/spec-handover
- [ ] T004 [US1] Slot `editedRestoredShowsEachPlacesCounts`: the same journey with `addVersionAndBranch(R)`; expect R 4 and S 3; same planted case
- [ ] T005 [US1] Register in tests/workspace_cli.cmake: `add_test(NAME backlog.mg3116.ac01 COMMAND mg_qt_tests test_ws_cli_library editedOriginalShowsEachPlacesCounts)` and `backlog.mg3116.ac02 ... editedRestoredShowsEachPlacesCounts`, with the same properties as the neighbouring backlog.cap_0228.ac07 line (environment, TIMEOUT)
- [ ] T006 [US1] Only if T002/T004 fail on the product (not on the test): fix inside `printEntry` or the JSON entries writer in src/cli_ws/ws_cli.cpp (no stored format change, FR-006), and note it in the feature's spec notes

## Phase 3: Polish

- [ ] T007 Run the feature and regression regexes through the test pool (quickstart.md)

Paths are compared after `QDir::cleanPath(QFileInfo(p).canonicalFilePath())` on both sides, since the library stores
canonical folder text (scanRoot uses canonicalText for unreadable places and the sighting's own path otherwise).

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T007; T006 conditional after T002/T004.

## Parallel

None worth splitting (one test file, one cmake line pair).

## Strategy

About 1 h; no split; no GUI.
