# Contract: notation correction (MG-2277)

`CorrectionOutcome mg::analysis::correctNotation(Composition& song, const NotationCorrection& correction)`

- Key: sets `song.key` and `keyDeclared = true`. Change line "opening key set to tonic T SCALE".
- Meter: sets the opening meter; tempos copied; later meter changes, key changes and section bounds keep their ticks and
  move to the bar that starts there. Change lines "opening meter set to N/D", "meter change at bar A is now at bar B",
  "key change at bar A is now at bar B", "section \"L\" is now bars A-B".
- Chords present: line "chord labels are kept as imported".
- Refusals (song unchanged): `notation.bad_key` (tonic outside 0..11, unknown scale), `notation.bad_meter` (meter the
  song's timing cannot use), `notation.would_move` (a later event would fall inside a bar); each with one sentence ending
  "nothing was changed".
- Same notation: applied=true, changed=false, reason "The song already has this notation; nothing was changed."
- Never changes notes, tempos or chord events. Never runs unless called.
