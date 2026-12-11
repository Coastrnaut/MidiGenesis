# Data model: RP-206

| Entity | Fields | Rules |
|---|---|---|
| Driver row | path, sha256, mtime EST, markers checked, check position, pause wording, verdict (checks / no check / helper) | from driver text only; candidate until the lead confirms |
| Wording family | family, wording, drivers | a line matching no family does not count |
| Lane row | lane, driver, paused line or ENDED reference (lead-quoted), time EST, verdict | one per lane/driver able to run before the window ends |
| Window record | marker set, start time, builds/gates/token holds in window, overall | start time > latest paused line; counts 0 |

State: window record `not ready` → `ready` (all rows paused/ended) → `started` (start time recorded) → `closed`
(builds/gates/tokens count from the lead's process log).
