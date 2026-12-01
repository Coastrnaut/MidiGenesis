# Research: MG-563 Disk full and access failure

Sources: S550 (SQLite result codes, reused), S920 (Microsoft, How AccessCheck Works, new). Notes in
docs/round3/research/mg-563-disk-full-and-access-failure.md.

## R1 Uncertain commit outcome
- Decision: on the retry after a failure, a stale refusal whose refreshed head equals the pending music confirms the
  earlier save (saved, no new version).
- Rationale: an error can be reported after the commit step ran (S550: extended I/O error codes are reported by the
  engine for failures during sync/unlock; the outcome to the caller is an error while the database may hold the change).
  Content equality with the stored head is exact evidence that nothing is lost.
- Alternatives: keep the sticky failure (rejected: never resolvable, paid work paused forever); re-commit blindly
  (rejected: duplicate version or stale write).

## R2 Quota stand-in
- Decision: engine `max_page_count` a few pages above the current size (`limitPagesForTest`).
- Rationale: the engine itself reports SQLITE_FULL, the same primary code as a full volume or exhausted quota.
- Alternatives: NTFS quotas (rejected: administrator rights, machine-wide); filling the disk (forbidden).

## R3 Real permission faults
- Decision: read-only attribute; explicit deny ACE for the current user (deny write on the file; deny add-file on the
  folder). S920: an access-denied ACE that matches any requested right ends the access check with denial, so an explicit
  deny placed first is decisive even when the user owns the file; the owner can still rewrite the DACL to undo it.
- Alternatives: running as another user (rejected: credentials).

## R4 Lock held by another program
- Decision: a child process opens the song with Qt SQLite and holds BEGIN IMMEDIATE until told to stop.
- Rationale: matches the real case (another program), not just another connection in the same process.

## R5 Export while failing
- Decision: reuse MG-353 exportArchive (VACUUM INTO snapshot: a reader under WAL, not blocked by the other writer) and
  MG-350 writeRecoveryCopy for the shown music.
