# Contract: accompanyPlayedPart (MG-1535)

`Result<Composition> accompanyPlayedPart(const Composition& played, StableId track, const AccompanyOptions& = {},
AccompanyReport* = nullptr)` in `midigenesis/generators/harmonize.h` (Qt-free).

- Refusals: `accompany.unknown_track` (no track with that id), `accompany.unpitched_part` (role Drums or Percussion),
  `accompany.empty_part` (no notes), then any `harmonize.*` code unchanged.
- Timing: `out.timeMap` equals `played.timeMap` (ppq, tempos, meters); key, keyChanges, keyDeclared and tempoDeclared
  copied.
- Tracks, in order: the played track (unchanged), `CHORDS`, `BASS`; new ids allocated after the played song's ids.
- Chords: `harmonizeMelody(played notes, timeMap, key, first bar, bar count, {grammar, splitBars, chord register,
  tolerance})` over `melodyBarRange`.
- Chord track: `chordTrackNotes(chords, chordLow, chordHigh)`; bass: per chord, one note at its start for its span,
  pitch = the lowest pitch in [bassLow, bassHigh] with the chord root's pitch class, velocity 80.
- Deterministic.
