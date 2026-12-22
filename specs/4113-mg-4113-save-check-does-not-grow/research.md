# Research: MG-4113

## R1 The fault (confirmed in code)

- src/cli_ws/studio_host.cpp:172: every write command (`write == true`, not `--dry-run`) calls
  `hold->opened.store->integrityProblems()` before `guard->recheck`.
- src/workspace_qt/sqlite_store.cpp:2240 `integrityProblems`: `PRAGMA integrity_check`, `PRAGMA foreign_key_check`,
  `SqlBlobStore::verifyAll()` (SELECT every blob and re-hash it) and the record checks: every part grows with the history.
- Confirmed: the fault is there.

## R2 What a write already verifies

- Decision: rely on the verified reads for objects beyond the current versions.
- Rationale: `SqlBlobStore::get` (sqlite_store.cpp:211) re-hashes every object it returns (ws.blob.corrupt on mismatch);
  `SqlBlobStore::put` (sqlite_store.cpp:187) re-hashes a stored copy before reusing it (ws.blob.corrupt). The service
  reads a version's envelope and parts through `loadEnvelope` (service.cpp:72) before building on it.
- Alternatives: a counting wrapper of the whole store reader (41 virtual methods) - rejected as too large for the gain.

## R3 The write check

- Decision: `checkWriteScope(WorkspaceStore&)` reads `branches()`; for each branch with a head: `revision(head)` (1
  object), the envelope blob (1 object) and every blob the envelope names, through `decodeEnvelope` with a counting
  lookup. Problems are "branch <name>: version <id>: <code>: <message>". The count grows with branches, not versions.
- Alternatives: `PRAGMA quick_check` before each write - rejected (it reads every page, so it grows with the history);
  only the target branch - rejected (the studio command does not hand the branch to the host; every head is still
  bounded).

## R4 Where the whole history is still checked (AC-2)

- `midigenesis_ws health` (ws_cli.cpp:921), backup (backup.cpp:143), restore (restore.cpp:122, 239) and the studio's
  opening (MG-4049). Unchanged by this feature.

## R5 One rule with MG-4049 (AC-4)

- Studio window: whole history at its opening (MG-4049), then each edit builds on verified reads.
- Studio command line: the write check (current versions) plus verified reads, before each write.
- `midigenesis_ws command/branch/...` (ws_cli.cpp `guardIntegrity`): keep the whole-history check; stricter, still meets
  the rule; not named in the fault.

## R6 Person's way and the count

- The tests call `mg::wscli::run` with `studio edit apply ... --project DIR` and `health DIR --json`, as
  tests/cli/studio/edit/test_r6_studio_edit.cpp does; the 200 versions are made with `DocumentBridge::edit` on the
  folder before the command runs. The count is read by running `checkWriteScope` on the same folder (spec Clarification
  1: no new envelope field).
