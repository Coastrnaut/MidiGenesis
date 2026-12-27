# Research: Ask before an older song is upgraded

All facts were read at 208525ac6c.

## R1. Where a song file is opened for writing

| Place | Used by | Upgrades an older song |
|---|---|---|
| `document.cpp` `attachImpl` | every opening of the studio (below) | yes, the only place in the studio |
| `document.cpp` `writeSongFolder` | a new AI song | no: `AiNewSongWindow::newFolder` gives a folder that isn't there yet |
| `document.cpp` worker, journal and writer openings | after `attachImpl` | no: the file has the present version by then |
| `ws_cli.cpp` `openForWrite` | every writing command, `backup`, `.mgarchive` export | yes |
| `studio_host.cpp` `openStudioProject`, `write` | writing `studio` commands | yes |
| `studio_host.cpp`, `dryRun` | trial runs | only a temporary copy |
| `mcp_main.cpp` | `midigenesis_ws_mcp` started with `--grant-propose` or `--grant-merge` | yes, at its start |
| `restore.cpp`, `archive_import.cpp` through `sqliteStoreOpener` | a new song from a backup or an archive | only the new song |

Searched: every call of `SqliteWorkspaceStore::open`, `openWorkspaceDirectory`, `sqliteStoreOpener` and `tryUpgrade` below `src`. `tryUpgrade` has no caller.

## R2. The studio's ways to `attachImpl`

`attachWorkspace` is called by `MainWindow::openSongWorkspace` (start with `--workspace`, and the start screen's recent songs), by the quick start and by the new AI
song. The last two make new folders. File > Open takes only `.mgproj` and song texts. The studio doesn't open the last song by itself. The recent list, the
folder checks, the safety-copy list and the restore preview open read-only or not at all.

## R3. Where to ask

- **Decision**: in `attachImpl`, after the read-only check and before the writable opening.
- **Rationale**: all ways meet there; the check has its own read-only connection, which is closed by then, so an answer of no leaves the file's bytes.
- **Alternatives considered**: inside the store's opening (rejected: a writable connection is open while the person thinks, and closing it can fold the journal
  into the file); at each caller (rejected: the next new caller would be silent again).

## R4. When nobody can answer

- **Decision**: no decider means no upgrade.
- **Rationale**: the harm is lasting; not opening is not.
- **Alternatives considered**: yes without a decider, as the recovery question does (rejected: that choice only adds marks, this one shuts out other programs).

## R5. The command line

- **Decision**: one line on the error output after the opening, with the exact folder of the copy.
- **Rationale**: only then are the upgrade and the folder's name facts. Output and exit code stay.
- **Alternatives considered**: a line before the upgrade (rejected: it could be untrue when the copy fails); a new field in `--json` (rejected: the output would change).
