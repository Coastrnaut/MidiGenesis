# Contract: corruption verdict (MG-564, test oracle)

`judge(copy, truth)` on a read-only connection, in order:

1. `SqliteWorkspaceStore::open(readOnly)` fails -> detected (code).
2. `integrityProblems()` fails or is non-empty -> detected.
3. `WorkspaceService::open` fails -> detected.
4. `verifyGraph(true)` fails or has findings -> detected.
5. `history("main")` fails, or any `snapshotAt` fails -> detected; any version whose canonical music differs from the
   truth, or a different history order -> silent.
6. A canonical dump of every table (sorted rows, type id + hex value) differs from the truth -> silent; equal -> harmless.

The damaged copy's SHA-256 must be unchanged after the verdict. Restore and import attempts are judged by: refused
(target folder absent) or accepted (every version equal to the truth).
