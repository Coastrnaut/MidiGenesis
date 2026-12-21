# Contract: `midigenesis mgl effects`

`midigenesis mgl effects PLAN [--seed N] [--sound-rules 1|2|3] [--json]`

Prints what each direction of PLAN changes in the notes. Reads only PLAN; writes no file. Exit codes as `mgl contrast`: 0 when the plan
compiles (directions without effect are findings, not failures), otherwise the code of the compile.

Text, one line per direction, then ramps and cadences:

```text
section A: ENERGY 0.2 TO 0.9: 42 notes change (loudness)
track PAD: PARAM voices = 3: no effect (without it the notes are the same)
ramp section A: energy 0.20 at the first note, 0.88 at the last (plan 0.20, 0.88)
cadence bar 16 authentic (main): heard G, C: as planned
cadence bar 16 authentic (main): heard G, Am: planned G, C: not realised
```

JSON: `{seed, directions: [{path, kind, text, state, changed_notes, changed: [aspect], as_meant, reason}], ramps: [{section, path,
first: {tick, planned, measured|null}, last: {...}}], cadences: [{bar, section, harmony, type, approach: {planned, heard|null, notes,
same}|null, arrival: {...}, realised, confirmed}], diagnostics: [...]}`. `diagnostics` holds one warning `mgl.compile.no_effect` for each
direction without effect.

`--sound-rules 3` (here and in `mgl compile`): TENSION leaves the loudness alone in a section with an ENERGY. A song in which that
changed a note has the metadata `mgl.sound_rules` = `3`; `studio reproduce` then uses rules 3.
