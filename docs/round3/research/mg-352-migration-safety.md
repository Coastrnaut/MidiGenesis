# MG-352 Migration safety: research notes

One new source (S770) and two registered sources (S700, S459) inform MG-352.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S700 | SQLite documentation, VACUUM | 2.1 VACUUM with an INTO clause | Writes a consistent snapshot into a new file and leaves the original unchanged; an interrupted copy can be incomplete. | A copy written by the engine and verified before publishing opens at the old version with every row. | Copying the live file (misses journal content); the backup API (not exposed by Qt Sql). | `test_workspace_migration` (upgradePublishesVerifiedCopy) |
| S770 | SQLite documentation, ALTER TABLE | 8. Making Other Kinds Of Table Schema Changes | Schema rebuilds begin a transaction first and commit after the last change. | A failure before any migration statement leaves the starting version with every row. | One transaction per step (would leave untested intermediate versions). | `test_workspace_migration` (failureAtEveryStatementKeepsOriginal) |
| S459 | SQLite documentation, Atomic Commit In SQLite | 1; 2; 4.2-4.6; 9.2 | Transactions appear atomic across crashes; the next open rolls back an incomplete one; disks that ignore flushes break the guarantee. | A process killed inside the migration leaves the old version intact. | Simulated power cut (not available; hardware validation stays separate). | `test_workspace_migration` (processKillInsideMigrationKeepsOriginal) |

Limitations:

- Process termination exercises the engine's recovery, not disk caches; a hardware power cut during an upgrade is not
  validated (MG-351 keeps that separate).
- Only upgrades from the embedded earlier versions (1..5) are exercised; the safety copy was not opened by an actual
  older MidiGenesis release.
- A newer schema is refused rather than opened read-only: this build cannot know what a newer layout means.
