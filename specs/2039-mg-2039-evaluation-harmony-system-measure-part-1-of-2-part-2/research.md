# Research: MG-2039

## R1 Sharing the chord rules with metric_song.cpp

- Decision: restate the two small rules (chord sounding at t: the last chord by stable start with start <= t < end;
  chord tone: chord pitch classes or root + planned tension) in the new module.
- Rationale: metric_song.cpp feeds the CHART and the song metrics; editing it to export helpers risks a value change and
  a re-review. A test asserts span share = onset share on boundary-free songs, which pins the two copies together.
- Alternatives: exposing FitContext from metric_song.cpp (rejected: touches CHART inputs).

## R2 Splitting a note's span

- Decision: collect the note's start, its end and every chord start and chord end strictly inside the note; between
  consecutive cut points the chord sounding at the cut's start holds for the whole piece (no chord event starts or ends
  inside it), so each piece gets one verdict.
- Rationale: exact, integer ticks, no sampling.

## R3 Where to show it

- Decision: the MG-668 instrument chord_fit tracks (`span_chord_tone_time`, `uncovered_ticks`) plus `span_pass_line`
  null and `span_note`. The instrument output schemas list chord_fit as a free object, so readers are unaffected.
- Alternatives: a new studio command or metric id (rejected: a registry id changes research's captures; a command
  adds catalogue governance for little value).
