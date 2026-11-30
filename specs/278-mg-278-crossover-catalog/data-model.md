# Data model: MG-278

- **CrossoverKind**: Section, Phrase, Rhythm, Harmonic, Motif; names "section", "phrase", "rhythm", "harmonic", "motif".
- **CrossoverOptions**: track (A track index, -1 = automatic).
- **NoteOrigin**: childNoteId, parent ('A' | 'B'), sourceNoteId (A: same id; B: B note id), pitchSourceId (rhythm: A note giving the pitch, else 0), transpose (semitones applied to the B pitch), shift (ticks added to the B onset), repaired (bool).
- **ChordOrigin**: childChordIndex, parent, sourceChordIndex, transpose.
- **ProvenanceSpan**: unit ("section <label>", "phrase <n>", "bar <n>"), startBar, bars (child), parent, parentId, track (child track index, -1 = chords / all tracks), sourceStartBar.
- **CrossoverChild**: child, kind, noteOrigins (track order, then child note order), chordOrigins (chord order), spans, repairs (text), transpose (tonic alignment).

Errors: `crossover.incompatible`, `crossover.no_material`, `crossover.locked`, `crossover.bad_options`,
`crossover.size_limit`, `crossover.invalid_result`.
