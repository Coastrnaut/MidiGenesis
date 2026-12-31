# Research: MG-4167 song-file-read-keeps-locks

## R1. Why a plain read of the song drops the writer's locks
- Decision: treat every plain open of a song file that this process has open through SQLite as a fault.
- Rationale: on POSIX, `fcntl` record locks belong to the (process, file) pair; closing any descriptor of the file
  releases all of them. SQLite's unix VFS avoids this for its own connections (one inode record per file per process,
  descriptors parked until the last lock is gone), but a QFile is outside that bookkeeping. In WAL mode every open
  connection holds a SHARED lock on the main file (read lock on PENDING_BYTE+2 = 0x40000002, 510 bytes); a closing
  connection that gets EXCLUSIVE thinks it is the last one, checkpoints and deletes `-wal` and `-shm`. Shown by
  MidiGenesis-tmp/lockdrop/lockdrop.py (Linux: helper files gone, second row lost; without the header read: kept).
- Alternatives: open the header through SQLite (`PRAGMA` on a temporary connection): rejected, the failed open is the
  reason we are here. Read with `pread` on SQLite's own descriptor: no public interface.

## R2. Order in `open`
- Decision: do the normal open first; look at the helper files and the header only after a read-only open failed.
- Rationale: a successful read-only open (the common case, and the case with a writer active, since the writer's
  helper files exist) then never touches the file. MG-2784's contract only needs the decision after a failure; the
  simulated-failure test option keeps working because it is decided by name now, before the header read.
- Alternatives: keep the pre-check but make it name-only: still reads the header whenever both helper files are
  missing, which is exactly the window after a writer's open and before its first read (no `-wal` yet). Rejected alone;
  kept in addition (R3).

## R3. Name-first check and the open-songs list
- Decision: `walWithoutSidecars` checks `-wal`/`-shm` by name (stat) first; then asks the process-wide open-songs list;
  only when neither helper file exists and the song is not open here does it read the header.
- Rationale: covers the window right after a writer's open in this process (no helper file yet): the list says the
  song is open, so no plain open happens and the first error stands (clarification 1).
- Key: `QFileInfo::canonicalFilePath()` after a successful open (resolves `..`, symbolic links and, on macOS, the
  stored letter case); the lookup uses the same function, so a relative or differently spelled path matches.
- Count, not a set: several connections of one process can have the same song open (studio, journal maintainer,
  writer queue, workers). The immutable fallback holds no locks and is not counted.
- Alternatives: per-store flag only: misses other stores of the same process. Global registry in mg_core: mg_core has
  no file handles and must stay Qt-free.

## R4. The close compaction's `-shm` removal
- Decision: after `PRAGMA journal_mode = DELETE` returns "delete", run `BEGIN EXCLUSIVE`; inside it, if the
  connection's journal mode is still "delete" and no `-wal` exists, remove `-shm`; then `ROLLBACK` and close.
  `BEGIN EXCLUSIVE` failing (busy) removes nothing; the outcome stays Done, `sidecarsRemoved` reports the truth.
- Rationale: in rollback mode `BEGIN EXCLUSIVE` takes the file's EXCLUSIVE lock; any other opener needs SHARED to read
  the header and waits. A writer that slipped in between the switch and our lock has switched to WAL, so `-wal` exists
  or our journal mode is no longer "delete", and nothing is removed.
- Windows: removing a mapped `-shm` fails there; harmless (unchanged behaviour). No production caller today
  (mg2784_close_compaction only), so the risk was latent.

## R5. Test design
- Lock check (AC-1): a probe program `song_lock_probe` (POSIX only) opens the song read-only and asks
  `fcntl(F_GETLK)` with a write-lock request on 0x40000002..+510; the answer `F_RDLCK` with the writer's pid means the
  shared lock is held. Run before and after a read-only open in the writer's process. Red with today's order
  (test option `headerReadFirstForTest`) on Linux. macOS (Mac probe, 2026-12-22 19:23): Apple's SQLite keeps its lock
  when the same process opens and closes the file. The macos-ci runner's Qt lost it (run 52902340679), most likely because
  the Qt of qt.io brings its own SQLite. So ac01 takes either answer to the planted order on macOS and names it.
  The probe's own descriptor is closed in the probe process, so it cannot drop the writer's locks.
- Lost save (AC-1, Linux): holder B (fault_lock_holder style, separate process) opens the song; A opens writable,
  opens read-only and closes it; B exits; both helper files must exist; A commits; C (a fresh process, the probe in
  read mode) reads the head and finds A's revision. macOS's SQLite keeps the helper files anyway, so this part runs on
  Linux only.
- Windows: the two POSIX cases print "skipped: Windows locks are not dropped by closing another handle" and pass; the
  order and list cases run everywhere.
- Source check: the header magic `SQLite format 3` is read with plain file functions only in sqlite_store.cpp
  (`walWithoutSidecars`) and backup.cpp (`openBackupCopy`, a copy). Grep in the test over src/.
