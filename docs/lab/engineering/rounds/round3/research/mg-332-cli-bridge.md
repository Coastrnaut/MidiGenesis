# MG-332 CLI bridge: research note

Feature: workspace-enabled command line `midigenesis_ws` and MCP host `midigenesis_ws_mcp`. Spec:
specs/332-mg-332-cli-bridge/. Decision context: ADR R3-0001 decision B (docs/lab/engineering/rounds/round3/adr/0001-workspace.md).

| Source | Claim used (paraphrase) | Decision | Test |
|---|---|---|---|
| S590 Microsoft Learn, MoveFileExW (winbase.h), parameter dwFlags | With the replace-existing flag a rename onto an existing name replaces it; moves across volumes need the copy-allowed flag and are then a copy plus delete; write-through waits until the move is on disk | Exports are written to a temporary sibling in the target folder (same volume) and renamed onto the target, so a failed export never leaves a partial file; an existing target is only replaced with `--overwrite` | tests/workspace_qt/test_ws_cli.cpp exportRefusals, exportMgprojRoundtripsScoreHash (no `.tmp`/`.bak` left) |
| S591 SQLite, Write-Ahead Logging, section 5 "Read-Only Databases" | Since 3.22.0 a WAL database can be read without write permission when the `-shm`/`-wal` files exist or the directory is writable (so SQLite can create them), or with the immutable parameter | Inspect, validate and export use a read-only connection without the project lock; the guide states that SQLite may create the companion files while the database and lock files stay unchanged | test_ws_cli readCommandsLeaveFilesUnchanged, readsWorkWhileHeldAndLeaveFilesUnchanged (SHA-256 of both files) |
| S360 SQLite WAL (already registered) | Readers do not block the writer and see a consistent snapshot | Reading while the studio writes is safe | same tests |

Limits: the documents describe the operating system and engine behaviour, not this program; the copy of a file on a
network share or across volumes is outside the tested matrix (exports are refused only when the folder is missing).
No performance claim is made.
