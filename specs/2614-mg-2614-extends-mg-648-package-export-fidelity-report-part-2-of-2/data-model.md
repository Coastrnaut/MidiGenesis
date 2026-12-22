# Data model: MG-2614

**FormatFidelity**: target (`full_composition.mid` | `tracks` | `score.musicxml`); read_back {ok, error}; files (int >= 0);
notes, read, matched_intervals, overlaps, drop_items (int >= 0); losses {note_missing, note_added, note_start, note_length,
velocity, articulation} (int >= 0, all present).
