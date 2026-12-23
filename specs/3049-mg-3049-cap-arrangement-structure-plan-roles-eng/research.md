# Research: MG-3049

## R1 Which migration
- Decision: the plan-to-MGL 0 -> 1 migration (`round1_song_plan_to_mgl1`), the A2 path of `realisePlanThroughMgl`.
- Rationale: the only plan migration in the product; "plan.roles" is the plan's per-track roles.

## R2 Current behaviour (read from src/mgl/format.cpp legacyToMgl1)
- Section harmony: split on white space, each item must be a roman numeral or chord symbol, one bar per item, named
  `<label>_harmony`; the section names it. Track: role kept, name from the role, engine and instrument kept when they
  are identifiers; `instruments_applied` is dropped with a note. So both are expected to survive; the check proves it
  and guards it.
- MGL compiler: a track's role wins over the instrument's own role (`planRole`), so "choir" (an Other-role instrument)
  stays on the chords track.

## R3 Choir program
- Decision: read the program from the instrument table (`theory::findInstrument("choir")`), not a literal.
