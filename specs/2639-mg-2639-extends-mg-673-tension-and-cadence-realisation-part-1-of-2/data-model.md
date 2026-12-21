# Data model: MG-2639

`mgl::CadenceTrackEvidence`: track (name), outcome ("met" | "missed" | "no_note"), hasNote, pitch, tick, bar (1-based
score bar of the note start), lengthTicks (at the check).

`mgl::CadenceEvidence`: type (authentic | half | plagal | deceptive), harmony, section (name), phrase (>= 1),
bar (1-based score bar of the arrival chord), startTick, endTick, key ("G major"), approach (optional chord: text as
written, symbol as spelled, root pitch class), arrival (chord: text, symbol, root), targets (pitch classes), tracks
(CadenceTrackEvidence, arrangement track order), realised (some track has a note and none misses).

`CompileResult::cadenceEvidence`: vector of CadenceEvidence in time order; empty when the plan has no CADENCE.
