# Data model: MG-2630

All types are in mg_core (Qt-free), read-only, built in memory per call.

## SeedComparison (registry_report.h)
- `seeds` (1..N), `realisationsA`, `realisationsB` (seed, score hash), `bootstrap` (MG-667 settings), `registrySize`.
- `specA`, `specB` (file name, sha256): filled by the CLI, never a directory.
- `rows`: one `SeedComparisonRow` per registered metric, registry order:
  - `id`, `family`, `kind`
  - `a`, `b`: `SeedMetricStats` (known, unknown, mean?, sd?, ciLow?, ciHigh?) exactly as `summarizeSeedValues`
  - `difference?` = b.mean - a.mean when both means exist
  - `differenceLow?`, `differenceHigh?` when both sides have known >= 2
- Validation: n in 1..100 (`analysis.seeds.n`); a failing realisation on either side returns its error, no partial result.

## ComparisonSample (registry_report.h)
- `perSide` (vector of counts; one entry per column), `seedSpread` (bool), `interval` (bool), `note` (text).
- Single-sample reports: perSide all 1, both flags false, note "one sample per side: no seed spread or interval; use
  studio analyze seeds --against for seed-aware comparison".

## LeapReport (leap_response.h)
- `reason` when there is no melody line at all (then the leap list is empty).
- `leapsTotal`, `leapsListed` (<= 4096), `leaps`: `LeapResponse`
  - `index` (0-based note index of the leap's first note), `position` (MusicalPosition; text "bar.beat.tick"),
    `interval` (signed semitones), `direction` (up | down)
  - `recovery`: {qualified, answered, step (1 or none)}; `gapFill`: {qualified, answered, step (1..3 or none)}
- `rules`: two `LeapRuleSummary` (`melody.leap_recovery`, `interval.gap_fill`): leaps, qualified, coverage? (qualified /
  leaps), answered, answeredAtOnce, answeredLate (always 0 for recovery), share? (answered / qualified), `unknown`
  (the registered metric is unknown for a missing or too short line) and `reason` when coverage or share is null.
- Invariant: share equals the registered metric's normalized value whenever that metric is known; null when it is unknown.
