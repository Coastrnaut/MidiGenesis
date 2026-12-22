# Data Model: MG-3941

## ExcludedBarsInput (studio, per render)
- `listing`: `Result<mg::ai::ExcludedBarListing>`: the core result (rows of reason, track, firstBar, lastBar; text).
- `context`: the request's scoped context JSON (object with `scope.startBar`, `scope.bars`, `tracks[].ref`,
  `tracks[].notes`); null when the host has none (then the check fails, FR-006).
- `songBars`: the song's bar count (>= 1 for the check to pass).

## Section state (derived)
| State | When | Shown | Send |
|-------|------|-------|------|
| hidden | no source | nothing | as before |
| listed | listing ok, check ok, rows > 0 | rows + core text | as before |
| none | listing ok, check ok, rows = 0 | "No bars are left out of this request." + core text | as before |
| mismatch | listing ok, check fails | mismatch message with the check's code | unavailable |
| unlisted | listing error | "could not be listed" message with the error text | unavailable |

Recomputed on every render (opening, each sharing toggle).
