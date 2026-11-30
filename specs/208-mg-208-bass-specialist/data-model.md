# Data model: MG-208 Bass specialist

- **BassMeasures**: notes, notesInRegister, registerCompliance, chordChanges, chordToneAtChange, rootAtChange, chordToneShare, rootShare, bassOnsets, alignedOnsets, kickAlignment (-1 = no kick), flams, collisions, lockedCollisions (collisions of user-locked bass notes; reported, not disqualifying).
- **BassFinding**: code (`bass.register`, `bass.no_note_at_change`, `bass.non_chord_tone`, `bass.flam`, `bass.collision`, `bass.empty`), severity, bar, track, other track, pitches, chord, explanation.
- **BassReview**: bass track, kick track, register (low, high), measures, findings, summary, commentary, provenance, error, truncated.
- **BassRequest**: track ("" = first bass), section, candidates 1..8, strategies (optional), kick track (optional).
- **BassCandidate**: id, strategy, seed, notes (section notes of the dry run), measures, distance to current, score, rationale, transaction.
- **BassResult**: candidates, dropped, error, provenance.

Errors: `orch.bass.no_bass`, `orch.bass.bad_request`, `orch.bass.locked`, `orch.bass.infeasible`.
