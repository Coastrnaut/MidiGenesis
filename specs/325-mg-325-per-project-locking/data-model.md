# Data Model: MG-325 Per-project locking

| Entity | Fields | Rules |
|---|---|---|
| Lock file `<dir>/workspace.lock` | JSON description at offset 0; OS lock on 1 byte at offset 2^40 | decides ownership only through the OS lock |
| LockHolder | pid (uint32), app ("MidiGenesis"), appVersion (<= 32), startedAt (UTC), session (32 hex), state (held/released) | no host, user or path |
| LockDiagnosis | status (acquired/held_by_other), holder (optional), previousSessionCrashed, descriptionReadable, message | held_by_other: holder = current owner; acquired: holder = previous description if any |
| OpenedWorkspace | lock (null when read-only), store (shared), readOnly, diagnosis | writer iff lock acquired |

State transitions of the description: (absent | released | unreadable) -> held (acquire) -> released (clean release);
held -> held by a new session after a crash (reported as previousSessionCrashed).
