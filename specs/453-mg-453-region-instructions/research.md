# Research: MG-453 Region instructions

Sources: S811 (new, Ableton Live 12 Reference Manual, MIDI Tools), S560 (Live 12 MIDI note editor, registered).

## Decision: the instruction acts on chosen notes first, else on the time/track selection
- Rationale: S811 describes transformations acting on selected notes, else the time selection, else the clip loop, and
  generators filling the time selection; the same precedence makes a region instruction predictable.
- Alternatives: always whole tracks (rejected: unrelated edits); notes only (rejected: cannot add notes).

## Decision: show the payload scope before anything could be sent
- Rationale: Round 3 rule of minimized payloads with preview (section 6) and MG-487 payload inspector; showing counts
  of omitted material makes the minimization visible.
- Alternatives: send the whole song for context (rejected: data minimization, token cost).

## Decision: reuse the MG-362 checker for results
- Rationale: one authority for scope and lock checks; adds only the chosen-note rule.
- Alternatives: a second checker (rejected: duplicated authority).
