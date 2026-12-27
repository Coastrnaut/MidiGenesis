# Research: MG-4183

- Decision: a note, not a warning. Rationale: AC-2 (exit code as today); `mgl.compile.density_strong_beats` is a note too.
  Alternative: a warning; rejected, `--strict`-style callers could refuse a plan that is allowed.
- Decision: the static part names DENSITY 0 only. Rationale: validate runs no engine; DENSITY 0 is the one setting known to
  remove every engine note (the thinning keeps a note only when d > 0). Alternative: estimate engine note counts; rejected,
  a guess.
- Decision: the ENERGY entry rule is one function used by the compiler and the check. Rationale: a rested cell must not be
  named (AC-3) and the two must never disagree. Alternative: copy the rule; rejected.
- Decision: the MIDI bytes are proved against the sha that the build before this change writes for the test plan (taken
  from the batch Q try build, which does not hold this change). Alternative: compare with MUTE; rejected, a muted track may
  be written differently.
