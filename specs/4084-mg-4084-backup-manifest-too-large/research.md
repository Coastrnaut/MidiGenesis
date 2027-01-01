# Research: MG-4084

Source: research's reading, MidiGenesis-tmp/research-r/JPEND/XGG.md section "MG-4084", checked against main af4c1e41fc.

## Decision 1: leave out the history description, do not refuse

- Decision: when the manifest with history is over 64 MiB, write it without `snapshot.history`.
- Rationale: the history part is optional; `verifyBackupFolder` resets the recomputed history when the manifest has none
  (backup.cpp:459), also in older programs. Refusing ("report as failed") would mean the song never gets a backup again.
- Alternatives: refuse (rejected above); compress or split the history (new format, older programs cannot read it).

## Decision 2: write at 64 MiB, read folders at 256 MiB, archives at 64 MiB

- Decision: the written limit stays 64 MiB; the folder reading limit is 256 MiB with `Json::Limits.maxBytes` raised to the
  same value; the archive entry cap (archive_import.cpp:134) keeps `kMaxManifestBytes` (64 MiB).
- Rationale: every reader, old and new, reads every new backup; folders written by earlier programs between 64 and 256 MiB
  come back. Raising only the file limit leaves `Json::parse`'s own 64 MiB default (json.h:73), and the folder is still
  refused as "not a JSON object".
- `maxElements` (10,000,000 by default) is scaled by the same factor (x4) so a large valid manifest is not refused on
  element count; the depth limit stays.

## Decision 3: one reading step, used by the read-back

- Decision: `readBackupManifest(directory, limit)` replaces restore.cpp's `readManifest` and the manifest reads in
  backup.cpp; `createBackup` calls it on the staging folder before the rename.
- Rationale: AC-1b: a backup counts as made only if the function restore uses reads it.

## Decision 4: a one-hour wait in the scheduler

- Decision: `retryNotBefore_` after a failed scheduled tick; unreadable folders named with a time T hold the schedule
  until T + 1 h when no readable scheduled backup is newer.
- Rationale: the GUI calls `tick` every 60 s (mainwindow.cpp:883); the wait belongs to the scheduler, which already owns
  the due time, so the GUI is unchanged.
- Alternatives: a longer interval in the GUI (would also delay normal schedules); persisting the wait (no store field for
  it; the folder-name rule covers restarts after an unreadable write).

## Decision 5: the space rule counts readable backups only

- Decision: `planRotation`'s quota total sums the bytes of listings with a manifest; unreadable folders are still counted
  in the status (`bytesUsed`, new `invalidBytes`).
- Rationale: AC-1c: their bytes never cause a readable backup to be removed; they are never removed themselves (already
  true: `isScheduled` needs a manifest).

## Decision 6: test seams

- `BackupRequest::manifestLimit` (test only) lets 100 versions cross a 20 kB limit instead of ~65,000 versions crossing
  64 MiB. `BackupRequest::faultForTest` names steps ("copied", "manifest") so a full-disk error (`ws.store.disk_full`) can
  be injected after the copy exists, and a child process can be terminated there (kill during the copy).
- The 64-256 MiB folder case uses a valid manifest padded with whitespace to 70 MiB: the parser ignores whitespace, so
  only the limits decide.
