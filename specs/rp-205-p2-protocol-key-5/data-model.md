# Data model: RP-205

| Entity | Fields | Rules |
|---|---|---|
| P2 protocol ref | path, commit, blob sha256, order sha256, batch sha256s | must match main |
| Difference row | item, alloc value, protocol value, owner words + time quoted, note | committed protocol governs |
| Lane rule row | rule, protocol section, present | from protocol text only |
| Test evidence | path, sha256, mtime EST, summary line | "0 failed" and no FAIL line = passing |
| Release fact | F1..F4, text (b109 §4), source, time EST, verdict | source is the lead's report or commit |
| Release record | facts, record time, frozen key-5 sends before it, overall | "released" only with 4/4; sends before = 0 |

State: release record `not released` → `released` once F1..F4 are all sourced and dated after the last of O, P5, P2
reconciliation lines.
