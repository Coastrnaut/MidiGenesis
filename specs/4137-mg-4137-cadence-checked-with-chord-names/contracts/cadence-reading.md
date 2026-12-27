# Contract: cadence goal reading (MG-4137)

## mgl validate
- Readable chords, goal differs: `mgl.harm.cadence_mismatch` (error with numerals, warning when a chord is a name), message
  `cadence goal '<goal>' (CADENCE <GOAL>) at harmony bar <n> but <prev> -> <last> is not a cadence|a <type> cadence`,
  chords as written, exit as today for an error. Same code and form for numerals and names.
- A chord not readable in the key: no new finding (an unknown chord quality is reported by the existing rule).

## mgl effects (text)
- `cadence bar <b> <type> (<harmony>): heard <...>: as planned` only when the goal is met and both chords are heard.
- Goal not checked: `cadence bar <b> <type> (<harmony>): heard <...>: goal not checked (<reason>)`.
- Goal missed (names): `...: goal missed (<prev> -> <last> is not a cadence|a <type> cadence)`; the finding is in `diagnostics`.
- Goal met, chords not heard: today's "planned ...: only the last chord is as planned" / ": not realised".

## mgl effects --json
- each cadence: existing fields plus `"goal": "met"|"missed"|"not_checked"`, `"goal_reason": "<text>"|""`.
