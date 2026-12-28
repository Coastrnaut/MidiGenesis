# Tasks: Archive cross-machine round trip with the schema version checked (MG-1832)

**Input**: spec.md, plan.md, research.md, contracts/archive-roundtrip.md
**Feature test regex**: `^workspace\.archive_cross_machine_roundtrip$` (slots `crossMachineRoundtrip` and
`missingSchemaVersionRefused` of `test_workspace_archive_import`). Reruns:
`^test_workspace_archive_import$|^core\.workspace_archive_import_standalone$|^test_fault_archive_portability$`.
**Planted faults** (each must fail the test): (a) the manifest check accepts a missing `schemaVersion` (default 1) →
the missing case imports; (b) the import keeps the source's absolute path for the database → fails once the source is
deleted; (c) the alternative branch not exported → its head hash is missing; (d) the range check accepts 0.
**Split**: none (about 1 h). **Song kinds**: workspace songs (portable archives hold workspace songs only).

## Phase 1: Setup

- [X] T001 Re-read `src/workspace/archive.cpp:139-195` and `src/workspace/archive_import.cpp:150-165`, and the slots
  `initTestCase`, `importEqualsSourceAndLeavesSourcesUnchanged` and `newerSchemaRefused` in
  `tests/workspace_qt/test_workspace_archive_import.cpp`; no changes.

## Phase 2: User Story 1 - round trip to another machine (P1)

- [X] T002 [US1] Add slot `crossMachineRoundtrip` to `tests/workspace_qt/test_workspace_archive_import.cpp`: copy the
  fixture song into a slot folder, add an alternative with one edit, record each branch head's content hash, close the store,
  export an archive with an `ExportRequest` that has no assets (assets are MG-1639's check), copy only the archive into a new `QTemporaryDir`, delete the slot's song folder, import into that new tree →
  ok; for main and the alternative the imported head's content hash equals the recorded one; the imported song's
  schema version equals `ArchiveManifest::schemaVersion`; the archive file's SHA-256 is unchanged. Only the archive and
  SQLite modules are used: no network object exists in the test (FR-004).

## Phase 3: User Story 2 - missing schema version refused (P1)

- [X] T003 [US2] Add slot `missingSchemaVersionRefused`: rebuild the archive as in `newerSchemaRefused` with the top
  manifest's `schemaVersion` field removed → import refused with `ws.archive.manifest` and the target folder absent;
  the same with `schemaVersion` 0 → `ws.archive.manifest`, target absent.
- [X] T004 [US2] Register in `tests/workspace_saving.cmake` after the `test_workspace_archive_import` lines:
  `add_test(NAME workspace.archive_cross_machine_roundtrip COMMAND mg_qt_tests test_workspace_archive_import
  crossMachineRoundtrip missingSchemaVersionRefused)` with the ENVIRONMENT of the `mg_add_qtest` test, RUN_SERIAL TRUE
  and TIMEOUT 300.

## Phase 4: Polish

- [x] T005 Re-configure, build `mg_qt_tests`, run the feature regex and the reruns; apply planted faults (a)-(d) one at (ticked 2026-12-26 from the logs, confirmed by the outside reader's second look (closeout-gate8-reader.md, Second look): green, gate 8, MG-1807 run 20261226T203601Z at c2fe184ad3: "Test #4908: test_workspace_archive_import ... Passed", "Test #4909: workspace.archive_cross_machine_roundtrip ... Passed"; red with planted (a) and (d), integration check join-r2/g8b at c2fe184ad3, p33-1832-a-missing-default-1.log and p33-1832-d-range-accepts-0.log: "Test #4909: workspace.archive_cross_machine_roundtrip ...***Failed", "FAIL!  : TestWorkspaceArchiveImport::missingSchemaVersionRefused() 'r.error().message.find(says) != std::string::npos' returned FALSE"; green again in p33-clean.log ("Test #4909: workspace.archive_cross_machine_roundtrip ... Passed"); (b) and (c) have no product line to plant)
  a time (in a scratch copy, never committed) and confirm each fails; add the honesty-reasons entry
  (`tests/r6/end_user_paths/honesty-reasons.json`) and run `^governance\.(interface_index|r6_test_honesty)$`. If the
  check finds a real fault, fix it in a scoped change and note it here.
  Open (2026-12-24, group 2): workspace.archive_cross_machine_roundtrip passed (C:/GIT/MidiGenesis-tmp/group-logs/g2/test-1.log);
  plant (a) as written (missing read as 1) and plant (d) (0 accepted) did NOT turn it red: archive.cpp:308 refuses a manifest
  whose version differs from its snapshot's, so both are masked by a second guard; (a) as "missing read as this program's
  version" (planted-1832-a-missing-default-current-g2.patch) turned it and test_workspace_archive_import red. (d) has no
  single-line fault the test can show; the box stays open for the reader to judge. Logs: spec-handover/MG-1832-plants-run-2026-12-24/.
  Note (2026-12-23, group 2): T001 read: archive.cpp archiveManifestFromJson refuses a missing schemaVersion ("is incomplete")
  and a value below 1 ("has an invalid schema version"), both ws.archive.manifest; archive_import.cpp readArchiveManifest
  checks 1..kSchemaVersion. T002-T004 written in the code copy (slots crossMachineRoundtrip, missingSchemaVersionRefused;
  registration in tests/workspace_saving.cmake), not built or run yet, so their boxes stay open. Planted faults as patches:
  C:/GIT/MidiGenesis-tmp/spec-handover/planted-1832-a-missing-default-1.patch and planted-1832-d-range-accepts-0.patch.
  (b) and (c) have no product line to plant: the import never stores a source path, and the export copies the whole song
  database, so no single branch can be left out; the test checks both by deleting the source and comparing both heads.
  No honesty entry is needed: the new test has no PASS_REGULAR_EXPRESSION.

## Dependencies

T001 → T002 → T003 → T004 → T005 (one test file).

## Implementation strategy

Both stories in one pass; test-only unless a fault appears.

## Gate 4c review (2026-12-25)

- T005 open: the tests passed in gate 4c, but planted fault (d) (zero accepted) was never shown red (masked by archive.cpp:308), so 'confirm each fails' is not met; the reader must judge whether (d) is waived.
