# Research: MG-2784

## R1 Removing the helper files safely
- Decision: leave write-ahead logging on close with the engine's journal-mode switch (to the rollback journal).
- Rationale: the engine performs it only with exclusive use, folds the log and deletes both helper files itself. No
  file is deleted by our code, so a file another process uses is never removed.
- Alternatives: delete the files after close (unsafe with another process); engine file-control to stop persisting the
  log (needs the engine handle, not portable through the Qt driver).

## R2 Read-only open without helper files
- Decision: reopen with the engine's "immutable" URI parameter in read-only mode, only when the normal read-only open
  failed and both helper files are missing and the header says write-ahead.
- Rationale: with no helper files no writer is active, and the immutable mode needs neither locks nor helper files.
- Alternatives: open writable to recreate the files (writes; refused for read-only openers); fail (the bug).

## R3 Simulation
- Decision: `SqliteOptions::simulateMissingSidecarFailureForTest` makes the first read-only open fail as the platform
  engine does ("unable to open database file"); it changes nothing else.
- Rationale: the Windows engine does not fail; the test must still prove the fallback path.

## R4 Why the header check discriminates
- The Windows engine removes the helper files after the last close even in write-ahead mode, so file absence alone
  cannot tell MG-344 from this feature. The header's journal-mode bytes (2 = write-ahead, 1 = rollback) are what makes
  a later read-only open independent of helper files on every platform.
