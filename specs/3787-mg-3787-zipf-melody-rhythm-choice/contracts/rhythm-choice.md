# Contract: zipf_melody rhythm choice (MG-3787)

Parameter `rhythm` of engine `zipf_melody` (version 1): whole number, min 0, max 2, default 0, opt-in, unit
"choice (0 steady eighths, 1 Zipf note values, 2 long-short)".

| value | rhythm |
|---|---|
| 0 | steady eighths (240 ticks), today's output |
| 1 | 64 note values drawn by Zipf's law over eighth, quarter, sixteenth, dotted quarter, half (start-bar beat), in turn |
| 2 | quarter, eighth in turn (start-bar beat) |

- The scale-degree sequence is the same for every value on one seed.
- Refusals (registry): `registry.param_range` for values outside 0..2; fractions are refused as non-whole by the
  parameter checks of every surface (MGL `mgl.sem.param_integer`-style whole-number check, `params.integer`).
- Check: CTest `backlog.cap_0504.ac03_zipf_melody_rhythm_choice` (driver `zipf_rhythm_check`, pass text
  `zipf_rhythm_check: OK`).
