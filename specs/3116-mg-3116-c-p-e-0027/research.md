# Research: MG-3116

## R1 Same identity after restore
- Decision: rely on MG-349 restore copying the store (workspace record included); the test asserts it via
  `midigenesis_ws info --json` id on both folders before editing.
- Alternatives: a restore that mints a new identity (rejected: not the product's behaviour; the feature would not exist).

## R2 Where the edit happens
- Decision: one `WorkspaceService::commit` on main through `openWorkspaceDirectory` + `WorkspaceService::open`
  (service.h:268), as test_ws_cli_backup.cpp's song maker does; the helper is copied into the library test (a
  few lines) rather than shared, keeping files disjoint.

## R3 Backup folder not sighted
- Decision: the song's backup is written under `<song>/backups/`; scanRoot stops at a song folder, so only 2 places.
  The test asserts exactly 2 places.
