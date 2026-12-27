# Data model: MG-3378
PlayingTrack: + note_beats, note_seconds, pedal_sustained_beats, pedal_sustained_seconds (>= 0).
PlayingReport: + arrangement_beats, arrangement_seconds (> 0 when not empty).
Invariant per track: note + pedal_sustained + shortened + rest ticks = range ticks.
note.hanging extra.durations: located {imported_beats, repaired_beats, pedal_sustained_beats, arrangement_beats};
not located {arrangement_beats}.
