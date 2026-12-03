# Contract: engine parameters added by MG-621

## chord_snap (integer 0..1, default 0)
- 0: output identical to the engine before MG-621 (catalogue fingerprint unchanged).
- 1: after generation, every note with an onset on a strong beat whose pitch class is not in the chord sounding at the
  onset gets a pitch within a fourth in [register low, register high] with a chord pitch class: the candidate whose
  incoming four-interval pattern or outgoing interval already occurred earlier in the snapped line, then the nearest,
  then the one not farther from the previous note, then the lower one. Onsets, durations, velocities, motif ids and off-beat notes are unchanged. No
  chord at the onset, or no chord tone in the register: the note is unchanged.

## span (contour_* only, integer 0..14, default 0)
- 0: identical to before. N >= 2: the contour uses N + 1 consecutive scale pitches centred in the register (the whole
  register if it holds fewer). N = 1 behaves as 2.

## density_mode (track parameter, integer 0..1, default 0)
- Accepted in `TRACK ... { PARAM density_mode = 1 }` and `IN S { PARAM density_mode = 1 }` for tracks with an engine;
  never passed to the engine; not listed by the engine's catalogue entry.
- 1 with DENSITY d < 1: same kept notes as 0; each kept onset group lasts until the next kept onset, but not beyond the
  latest end among itself and the notes dropped before that onset, nor beyond the section end.

## Integer parameters
- Plan validation: `mgl.sem.param_integer` error, message `parameter 'NAME' = V must be a whole number`, hint
  `use A or B` (floor and ceil within range).
- MCP `generator.run` (and the convenience generator tools): error `registry.param_integer: ...` at `/params`.

## search_cadence_target 3/4 fix
- A section whose last phrase would be one bar with a single (cadence) slot after a half cadence joins it to the
  previous phrase. All previously successful inputs produce identical notes.

## Opt-in switches (decided during implementation)

`chord_snap` and `span` carry `ParamSpec::optIn = true`: their default reproduces the earlier output, and parameter
samplers (the discovery lab) leave them out (no random draw, not recorded), so earlier lab cycles reproduce exactly.
The contour engines' `density` stays non-integer (fractional legacy values are read as before). The strong-beat
diagnostic `mgl.compile.density_strong_beats` has severity note.
