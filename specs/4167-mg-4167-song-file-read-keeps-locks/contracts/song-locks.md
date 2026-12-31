# Contract: MG-4167 song locks

## `SqliteWorkspaceStore::open(path, options)` with `options.readOnly`
1. Runs the normal read-only open first. Success is returned as is; the song file is not opened with plain file
   functions.
2. Only after a failure with code ws.store.open, ws.store.io, ws.store.sql or ws.store.permission: if `-wal` or `-shm`
   exists, or `songOpenInThisProcess(path)`, the first error is returned. Otherwise the header is read; a write-ahead
   header goes on to MG-2784's unchangeable fallback with its re-checks (unchanged).
3. `simulateMissingSidecarFailureForTest` is decided by the helper files' names (no header read).
4. `headerReadFirstForTest` (test only): reads the header with a plain handle before the normal open, as before MG-4167
   (the planted fault).

## `songOpenInThisProcess(path)`
True while any not-yet-closed, non-immutable `SqliteWorkspaceStore` of this process has the same file open (canonical
path); false for a missing file.

## `closeCompacted()`
After a successful switch to "delete": `BEGIN EXCLUSIVE`; `closeCompactionRemovalForTest` is called; if the journal
mode is "delete" and no `-wal` exists, `-shm` is removed; `ROLLBACK`; close. Outcome, messages and `sidecarsRemoved`
as in MG-2784.

## Tests (mg_qt_tests `mg4167_song_locks`)
| Test name | Case | Checks |
|---|---|---|
| `backlog.mg4167.ac01` | ac01 | probe finds the writer's shared lock before and after a read-only open (POSIX; Windows skip); with `headerReadFirstForTest` the "after" answer is no lock on Linux (planted fault caught); on macOS either answer passes and is named (Apple's SQLite holds the lock, another may lose it); Windows skips (reader aa4d, 2026-12-23; macOS corrected 2026-12-31) |
| `backlog.mg4167.ac01_save` | ac01_save | Linux: both helper files kept after another program closes; the next save is read by a third program (other systems skip) |
| `backlog.mg4167.ac02` | ac02 | the open-songs list (open, relative path, two stores, close, immutable not counted); fallback of an unopened song still works; a failed read-only open of a song open here returns the first error |
| `backlog.mg4167.ac03` | ac03 | source check of the header magic; the close compaction's removal runs under the exclusive lock (a second connection's write is refused inside the hook) |
