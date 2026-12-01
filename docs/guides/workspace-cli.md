# Song workspace command line (`midigenesis_ws`)

MG-332. A separate program from the legacy `midigenesis` command line, which stays unchanged and Qt-free (it keeps
reading and writing `.mgproj`, MIDI and JSON files). `midigenesis_ws` opens song workspace directories through the
same workspace service, project lock and command format as the studio. It makes no network connections.

## Commands

| Command | What it does | Changes the workspace? |
|---|---|---|
| `midigenesis_ws create DIR --title TEXT` | New workspace in a missing or empty directory | creates it |
| `midigenesis_ws info DIR` | Identity, title, schema, branches and heads, newest version, whether another session is editing | no |
| `midigenesis_ws history DIR [--branch B] [--limit N]` | Versions of a branch, newest first (N 1..1000, default 20) | no |
| `midigenesis_ws validate DIR` | Database integrity, foreign keys, stored-object hashes, every version decodes | no |
| `midigenesis_ws export DIR --out FILE [--branch B \| --revision R] [--format mid\|mgproj\|json] [--overwrite]` | Writes a copy of one version | no |
| `midigenesis_ws command DIR --request FILE\|-` | Runs one `mg.workspace.command/1` request as you (the person) | only for write commands |

Add `--json` to `create`, `info`, `history`, `validate` and `export` for one machine-readable document.

## Safety rules

- Reading never takes the project lock: `info`, `history`, `validate`, `export` and read requests open the database
  read-only, so they work while the studio has the song open. SQLite may create the `-wal`/`-shm` companion files
  next to the database when they are missing (SQLite WAL documentation, section 5); the database file and the lock
  file are not changed.
- Writing needs the project lock. When the studio or another session holds it, write commands stop with exit code 7,
  name the holder (application, version, start time) and write nothing. Close the song there and run again.
- Requests act as the person whatever fields they contain (an `actor` field is ignored). A request prepared against an
  older version is refused as stale; locked notes and tracks stay protected.
- Exports are copies, never a second master: they are written to a temporary file and renamed into place, are never
  written inside the workspace directory and never replace an existing file unless you pass `--overwrite`.
- `validate` never repairs. When it finds problems, keep the workspace as it is and export an intact version or
  restore a backup into a new workspace.

## Exit codes

0 ok, 2 usage or unknown branch/version, 3 I/O (missing directory, not a workspace, cannot open or write),
4 malformed or oversized request (over 1 MiB), 5 validation problems, 6 export failure, 7 refused (in use, stale,
locked, read-only, busy, no change, existing target, target inside the workspace, create on a non-empty directory).

## Assistant access (`midigenesis_ws_mcp`)

`midigenesis_ws_mcp --workspace DIR [--grant-propose]` is a local stdio MCP server bound to one workspace. It offers
the song tools from MG-331 (`song.info`, `song.read`, `song.history`, and `song.propose` only with
`--grant-propose`). Without the grant it opens the workspace read-only and takes no lock; with it, it takes the lock
(exit 7 when held). There is no tool that approves, merges, changes locks or writes the main branch: you approve
proposals in the studio. The legacy `midigenesis_mcp` server is unchanged.
