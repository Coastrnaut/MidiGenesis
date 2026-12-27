# Data model: MG-1062

- RegenSpec (+): `motif` bool (default false), `registerLow`, `registerHigh` optional ints 0..127, low <= high; both
  require `contextAware`.
- RegenReport (+): `motifPlaced` int, `motifUnavailable` string ("" | no_hook | no_fresh_notes | song_start | empty_window),
  `motifOctaveShift` int (semitones, multiple of 12), `registerFolded` int, `leftOutRegister` int,
  `finalBeatRetargeted` int (last fresh notes moved to a chord tone in the final beat, FR-005).
- Errors: `regen.context_required`, `regen.bad_register`, `regen.context_conflict` (message names the motif span or the
  chord and the register).
- NativeVariantOptions: `contextAware`, `motif`, `registerLow/High` (same rules).
- Kit operations: `regen_basic/1`, `regen_context/1`; input: brief seed, params; output `song.mid`.
