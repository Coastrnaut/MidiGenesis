# Tasks: Strict restore refuses; salvage restore keeps intact versions and lists the lost ones (MG-1641)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/salvage-restore.md
**Feature test regex**: `^backlog\.cap_0229\.ac06_` (test `backlog.cap_0229.ac06_salvage_lists_damaged_versions`, a slot
of the QtTest program `test_salvage_restore`). Reruns: `^test_workspace_restore$|^test_fault_corruption$` (strict
restore and damage handling unchanged).
**Planted faults** (each must fail the test): (a) salvage skips the content hash check → a version with a changed blob
is kept; (b) lost versions dropped from the report → saved + lost ≠ total; (c) the source opened writable → its bytes
change; (d) the alternative branch dropped instead of re-forked → it is missing in the new song; (e) strict restore
calls salvage on damage → a folder is created; (f) equal versions told by their notes alone; (g) a version with new notes and new
locks stored as a lock change; (h) a branch without an intact ancestor passed over in silence; (i) the creation time left out of
the event. These are patches of the product; they run only on the owner's approval.
**Split**: MG-5385 (`window-salvage-restore`): the "Salvage restore" choice next to restore and the report view.
**Song kinds**: workspace songs only; classic `.mgproj` files keep their own text recovery.

## Phase 1: Setup

- [ ] T001 Re-read `src/workspace/restore.cpp` (`decodeAllVersions` :45, `checkTarget` :82 (since then `checkRestoreTarget`, public), `createRestoredWorkspace`
  :167, staging and rename), `include/midigenesis/workspace/service.h` (`branches` :273, `createBranch` :302, `graph`,
  `verifyGraph` :323, `snapshotAt`, `history`) and the blob tampering in `tests/workspace_qt/test_fault_corruption.cpp`
  :780-830; no changes.

## Phase 2: Foundational

- [x] T002 (log: closeout/logs-group-2/group2-green-1af310c7ef.log, backlog.cap_0229.ac06_salvage_lists_damaged_versions, 1af310c7ef; read: reads-night-2.md section 28) Create `include/midigenesis/workspace/salvage_restore.h` with `LostVersion`, `Refork`, `SalvageReport` and
  `salvageAsNewWorkspace(...)` exactly as data-model.md, `kSalvagedEventKind = "workspace.salvaged"`, and the error codes
  `ws.salvage.open`, `ws.salvage.nothing`; document "`saved + lost == total` always" and "On any error nothing is left
  at the target".

## Phase 3: User Story 1 - strict restore still refuses (P1)

- [x] T003 (log: closeout/logs-group-2/group2-green-1af310c7ef.log, backlog.cap_0229.ac06_salvage_lists_damaged_versions, 1af310c7ef; read: reads-night-2.md section 28) [US1] Write `tests/workspace_qt/test_salvage_restore.cpp` slot `strictRefusesDamage`: build a real SQLite song
  (8 versions: main 1-6, an alternative forked at 4 with 2 versions), back it up (`createBackup`), damage the blob of
  main version 4 and of the alternative's second version in the backup database (the `UPDATE blobs` pattern), then
  `restoreBackupAsNewWorkspace` → error `ws.restore.content`, target folder absent; an undamaged backup still restores.

## Phase 4: User Story 2 - salvage (P1)

- [x] T004 (log: closeout/logs-group-2/group2-green-1af310c7ef.log, backlog.cap_0229.ac06_salvage_lists_damaged_versions, 1af310c7ef; read: reads-night-2.md section 28) [US2] Implement `src/workspace/salvage_restore.cpp` (module glob, no CMake edit): open the source with
  `open(path, true)` (else `ws.salvage.open`); when the database's folder holds `kBackupManifestFile`, compare its
  recorded SHA-256 with the file (`sha256File`) and set `fingerprintMismatch`; `checkTarget`-equivalent refusals (`ws.restore.exists`,
  `ws.restore.target`); classify every version (research R2: `snapshotAt` ok and no `verifyGraph(true)` finding with it
  as subject); `ws.salvage.nothing` when none is intact; in a staging folder next to the target, create the new song,
  re-commit kept versions per branch in sequence order (main first, then branches by fork sequence; fork from the new
  copy of the nearest intact first-parent ancestor, recorded as a `Refork`; merges keep the first parent), kind
  restore by the person, reason "Salvaged version #N (<source id>)"; write one `workspace.salvaged` event (ids, numbers,
  codes and branch names, no paths, no music); rename staging to the target; on any failure remove staging and made folders.
- [x] T005 (log: closeout/logs-group-2/group2-green-1af310c7ef.log, backlog.cap_0229.ac06_salvage_lists_damaged_versions, 1af310c7ef; read: reads-night-2.md section 28) [US2] Add slot `salvageKeepsIntactAndListsLost`: on the T003 damaged backup → saved 6, lost 2, total 8;
  `lostVersions` names main #4 and the alternative's #2 with their branch and a `ws.*` code; main of the new song holds
  versions equal (canonical score hash) to source 1, 2, 3, 5, 6 in that order; the alternative is re-forked from the copy
  of #3 and `reforks` says so; `notCarried` lists sessions, proposals, named versions, checkpoints; the alternative's damaged head
  is listed as lost and its kept line ends at its own first version; `fingerprintMismatch` is true (the backup database
  was changed); the event is in the new song's history; neither the report fields nor the event payload contain the
  source or target folder text; the source database's SHA-256 is unchanged.
- [ ] T006 [US2] Add slot `salvageRefusals`: every version damaged → `ws.salvage.nothing`, no folder; a truncated source
  file → `ws.salvage.open`, no folder; existing target → `ws.restore.exists`, the existing folder unchanged; a kept
  version with a track lock keeps the lock; a song with an intact merge version keeps it with its first parent only and
  the report says its other parent was dropped.
- [x] T007 (log: closeout/logs-group-2/group2-green-1af310c7ef.log, backlog.cap_0229.ac06_salvage_lists_damaged_versions, 1af310c7ef; read: reads-night-2.md section 28) [US2] Register in `tests/fault_storage.cmake` after the MG-2112 lines: `mg_add_qtest(mg_qt_tests
  test_salvage_restore workspace_qt/test_salvage_restore.cpp)`, link `mg_workspace_qt Qt6::Sql`, and
  `add_test(NAME backlog.cap_0229.ac06_salvage_lists_damaged_versions COMMAND mg_qt_tests test_salvage_restore)` with
  TIMEOUT 600 and the same ENVIRONMENT as the neighbouring `backlog.cap_0497.ac02_*` test.

- [x] T009 (log: closeout/logs-group-2/group2-green-1af310c7ef.log, backlog.cap_0229.ac06_salvage_lists_damaged_versions, 1af310c7ef; read: reads-night-2.md section 28) [US2] Slots of the same program: `lostUnlock` (the version that cleared a lock is lost, the next has other notes), `restoreThatClearsAndChanges`
  (a restore by the command line's override), `equalVersionsAreNamed` (the version between two equal ones is lost; versions that differ only in
  constraints or a region lock are kept), `branchWithoutIntactAncestor`, `changedBackupFile` (strict refuses, salvage says that the fingerprint
  differs), `mergeKeepsFirstParent`, `targetInsideTheBackupIsRefused` (absolute, relative, through a link), `reportIsReadBack` (the stored report equals the returned one, also with 200 lost versions)
- [x] T010 (log: closeout/logs-group-2/group2-green-1af310c7ef.log, backlog.cap_0229.ac06_salvage_lists_damaged_versions, 1af310c7ef; read: reads-night-2.md section 28) [US2] The stored copy in the workspace service: a private step that only salvage can make, without the lock rule, the AI-notes rule and
  the private-marks rule; the content is validated and the base version checked as for every version

## Phase 5: Polish

- [ ] T011 [US2] `targetInsideTheBackupIsRefused` also names the backup through `\\localhost\C$` (as target and as source; it says so when the
  share can't be reached); `checkRestoreTarget` in src/workspace/restore.cpp compares each parent folder by identity (`holdsByIdentity`)
- [ ] T012 [US2] Slots `versionWithoutItsRowIsNamed` (with and without its record in the history), `branchHeadWithoutItsRowIsNamed`,
  `unknownStaysUnknown` (two neighbours gone) and `removedVersionsAreNotLost`; `sourceVersions` in src/workspace/salvage_restore.cpp reads the
  versions from the stored rows, the history and the free numbers instead of the walk from the branches' newest versions
- [ ] T013 [US2] Slots `damagedRecordsCostOnlyThemselves`, `unreadableRowIsNamed`, `everyMentionCounts` and `nothingIsClaimedThatIsNotKnown`
  (FR-009, SC-005 to SC-007); `StoreReader::readableHistory` and `readableRevision` (src/workspace/store.cpp, src/workspace_qt/sqlite_store.cpp),
  read by `sourceVersions` in src/workspace/salvage_restore.cpp only
- [ ] T008 Re-configure, build `mg_qt_tests`, run `^backlog\.cap_0229\.ac06_` and the reruns; add the honesty-reasons entry
  (`tests/r6/end_user_paths/honesty-reasons.json`) and run `^governance\.(interface_index|r6_test_honesty)$`.

## Dependencies

T001 → T002 → T003 → T004 → T005 → T006 → T007 → T009 → T010 → T012 → T013 → T008 (one test file; no [P] tasks). If the work exceeds about 3 h,
split per spec Assumptions: MG-1641 main branch only (T004 without re-forks), MG-1641b re-forks.

## Implementation strategy

MVP is both stories: the strict refusal and the salvage report are the two halves of the acceptance. The window part follows.
