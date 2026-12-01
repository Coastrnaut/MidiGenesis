# Data model: MG-562 Crash during manual edit

| Point | Badge at kill | Pending at kill | Expected after studio reopen |
|---|---|---|---|
| drag | saved (version of A) | no (preview only) | A, versions = acknowledged |
| debounce | pending ("Unsaved changes") | yes (C) | A, versions = acknowledged (C lost, bounded by the window) |
| debounce-elapsed | saved | no | C, versions + 1 |
| commit k before/after | - | - | A, or C exactly after the COMMIT statement ran |
| acked | saved | no | C, versions + 1 |

Helper JSON: crash fingerprint (with `scoreHash`) of the acknowledged state A, `scoreA`/`scoreB`/`scoreC`, badge,
`badgeText`, `pending`, `shown` (score hash on screen), `debounceMs`, `maxDelayMs`.
