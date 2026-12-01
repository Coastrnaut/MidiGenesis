# Contract: portable import helper (MG-567, test)

`fault_portable_import <archive> <target folder>` (tests/tools/fault_portable_import.cpp, links mg_workspace_qt only):

1. `importArchiveAsNewWorkspace(archive, target, "workspace.sqlite", sqliteStoreOpener())`; on error prints
   `error import <code>` and exits 2.
2. Opens `<target>/workspace.sqlite`, requires an empty `integrityProblems()` (else `error integrity`, exit 2).
3. Prints `profile <USERPROFILE>`, `transcripts <count of transcript records>`, `canonical <portableCanonical()>`; exit 0.

`mg::test::portableCanonical(WorkspaceStore&)` (tests/support/portable_canonical.h, Qt-free): JSON object
`{"fingerprint": persistenceFingerprint, "history": historyManifestToJson(buildHistoryManifest), "music": {revision id:
canonical score JSON for every revision in the inventory}}` dumped as text.
