# MG-340 Request intent journal: evidence

Source base: see source-revision.txt (the feature commit follows it). Host: owner's Windows 11 development machine,
MSVC + Qt 6.11.1 (QSQLITE, SQLite 3.53.0); schema oracles: Python sqlite3 3.49.1. Light-check policy: Release build +
targeted ctest, Qt-free core build + core ctest; Debug not built here.

| Log | What |
|---|---|
| red-phase-build.log, red-phase.log | 6 tests failing before implementation (migration 0005 not wired, journal/store stubs) |
| build-release.log | Full Release build (/W4 /WX clean) |
| ctest-release.log | `workspace|governance.|docs.|research` subset: 71/71 passed |
| ctest-crash-repeat5.log | test_workspace_crash (5 kill points incl. 3 MG-340 points) repeated 5 times: all passed |
| core-configure.log, core-build.log, core-ctest.log | Qt-free core-only build and workspace core tests: 11/11 passed |

Merge note for the lead: migration 0005_request_journal (version 5) coexists with the provider-budget migrations
0002-0004 of another branch. Expected textual conflicts: the foreach list in cmake/MidiGenesisWorkspaceSchema.cmake,
the extern declarations, pinned hashes and `migrations()` list in src/workspace/schema.cpp, and `kSchemaVersion` in
include/midigenesis/workspace/schema.h. Resolve by keeping all entries in version order 1,2,3,4,5 and
`kSchemaVersion = 5`. The adapter now verifies recorded migrations by version, and the schema tests/oracles derive the
expected list from the migration files, so no further test edits should be needed for 0002-0004 beyond their own.

Limits: the sender in tests is a local stand-in writing a request log; no provider was contacted. Exactly-once delivery
is not claimed. Process kill only (TerminateProcess). User-profile paths in logs are replaced by %USERPROFILE%.
