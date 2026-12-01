# Research: MG-332 CLI bridge

## R1 - Where does command-line workspace access live?

- **Decision**: Separate executables `midigenesis_ws` and `midigenesis_ws_mcp` linking `mg_workspace_qt`.
- **Rationale**: ADR R3-0001 decision B: the adapter needs Qt Core + Qt Sql; autocreator.md section 5 requires keeping
  the legacy Qt-free CLI and adding a separate workspace-enabled target. The MG-009 guards on `midigenesis` and
  `midigenesis_mcp` stay as they are.
- **Alternatives**: add a `workspace` subcommand to `midigenesis` (rejected: links Qt into the legacy CLI); load the
  adapter dynamically (rejected: plugin machinery for no user value).

## R2 - Read-only inspection while the studio edits

- **Decision**: open `workspace.sqlite` with the adapter's read-only option, without the project lock.
- **Rationale**: WAL lets readers proceed while one writer commits (S360); the read-only open never migrates or writes
  (MG-323 contract). No writable fallback when the read-only open fails.
- **Alternatives**: `openWorkspaceDirectory` (rejected for reads: it takes the lock when free, which would block the
  studio from becoming the writer during inspection).

## R3 - Export atomicity and overwrite

- **Decision**: temporary sibling then rename (`writeTextAtomic` with no backup) and refusal of an existing target
  without `--overwrite`; targets whose canonical path is inside the workspace directory are refused.
- **Rationale**: an interrupted export never leaves a truncated target; the workspace directory holds only the
  authoritative store (ADR "Exports are derivatives"). Replacing rename semantics on Windows: S590.
- **Alternatives**: direct write (rejected: torn target on failure).

## R4 - Exit codes

- **Decision**: legacy codes 0/2/3/4/5/6 plus 7 = refused (stale, locked, read-only, held, busy).
- **Rationale**: scripts can distinguish "try later / resolve conflict" from bad input. Error code strings from the
  service are passed through in `--json` mode.

## R5 - MCP host

- **Decision**: `midigenesis_ws_mcp --workspace DIR [--grant-propose]`, reusing the MCP server with
  `ServerOptions::songWorkspace`; read-only open unless the propose grant is given (then the lock is taken).
- **Rationale**: MG-331 tools exist but no shipped host binds them; the grant stays explicit at launch.

## Sources

S360 (SQLite WAL readers and one writer), S590 (MoveFileEx replace-existing semantics). Full entries:
docs/research/source-register.md; note: docs/round3/research/mg-332-cli-bridge.md.
