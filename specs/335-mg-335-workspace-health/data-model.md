# Data model: MG-335 Workspace health

No persistent data. In-memory report and guard state.

| Entity | Fields | Rules |
|---|---|---|
| HealthReport | integrity (ok/problems/unknown), problems[], lastCommit (sequence, id, time, author, branch), freeBytes?, minFreeBytes, readOnly cause, writesAllowed, issues[] | writesAllowed = integrity ok AND space ok-or-unknown AND not read-only AND no sticky failure |
| HealthIssue | code, message, action | every issue has a non-empty action |
| Guard state | integrity, sticky failure (Error?) | sticky set by disk_full/io/corrupt/permission from a write; cleared only by a passing recheck |

Read-only causes: held by another session (with the holder's app, version, start time), opened read-only, file not
writable (read-only attribute or folder not writable).
