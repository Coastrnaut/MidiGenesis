# Data model: MG-884

## Exemption (fixed table, seven entries)

| field | meaning |
|---|---|
| engine | catalog id |
| relation | always `transpose_equivariant` |
| reason | one sentence, names the absolute-pitch dependence |
| kind | `velocity` / `pitch_class` / `grid_range` / `voicing` |
| low, high | `velocity`: velocity range; `grid_range`/`voicing`: fixed MIDI range; unused when `moved_range` |
| moved_range | `grid_range` only: true = the moved requested range [low + k, high + k] |
| octaves | `pitch_class` only: largest allowed octave offset (absolute) |

## Bound check (per applied shifted case)

- velocity: same count; per index same onset, duration, pitch + k; velocity in [low, high].
- pitch_class: same count; per index same onset, duration, velocity; (moved - base - k) divisible by 12 and
  |(moved - base - k) / 12| <= octaves.
- grid_range: same count; per index same onset, duration, velocity; pitch in the range.
- voicing: same onset set; each moved note's (duration, velocity) equals one base note's at that onset; pitch class
  in the moved chord's pitch classes at the onset; pitch in the fixed range.

Result: `holds` or the first violation text (engine, k, note index, note).

## Recorded row addition

`exemption`: {`reason`, `bound` (kind and parameters as text), `bound_verdict` (`holds` | `fails`), `bound_cases`
(applied cases checked)}; `bound_violation` only when it fails.

## Audit rules (suite failure)

1. `transpose_equivariant` = `fails` and no exemption: `unexplained transpose_equivariant failure`.
2. exemption and verdict not `fails`: `stale exemption`.
3. bound verdict `fails`: `bound violation` with the first violation.
4. exemption table size not seven, or an exempted id not in the catalog: table error.
