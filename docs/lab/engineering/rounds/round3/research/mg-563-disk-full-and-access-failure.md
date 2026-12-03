# MG-563 Disk full and access failure: research notes

Round 3 research note. One new source (S920) informs MG-563 and one earlier source is reused (S550); both are recorded
in docs/lab/engineering/research/sources.json and docs/lab/engineering/research/source-register.md.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S920 | Microsoft Learn: How AccessCheck Works | DACLs | ACEs are checked in order; the first deny ACE matching any requested right ends the check with denial. | An explicit deny ACE for the current user gives a real permission fault in a temp folder without other accounts, and the owner can undo it. | Another user account (rejected: credentials); read-only attribute only (kept as an extra case). | `test_fault_disk_access` permissionFaults |
| S550 (reused) | SQLite result codes | Primary versus extended result codes | The engine reports full, busy, read-only and I/O conditions as distinct result codes, with extended I/O codes for failures during write and sync. | A reported I/O error does not prove the change is absent; the save path must re-read before deciding. | Treat every error as "not stored" (rejected: the indicator could never be confirmed). | `core.fault_autosave_uncertain_standalone`, matrix after-COMMIT points |

Decisions without an external source:

- Quota is represented by the engine's page limit a few pages above the file size; the engine's own "disk full" error is
  the same primary code a full volume or an exhausted quota produces. Real NTFS quotas need administrator rights and are
  not used.
- "Saved" is judged against an independent read-only connection, never against the writer's own state.
- An error reported after COMMIT ran is an uncertain outcome; the retry confirms it only when the stored head holds
  exactly the pending music.

Limitations:

- No physically full or failing drive, no real quota, no network share. The I/O, permission and busy codes of the
  injection matrix are simulated through the adapter's test statement hook; the quota, lock and permission families are
  real.
- The studio window is not exercised by this feature; it shows the same Qt-free save badge.
