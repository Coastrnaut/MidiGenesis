# Contract: MG-1525 per-file rule of export_report.json

Unchanged format (schema midigenesis.export_report version 1). Rules every report satisfies:

1. each item has one `target`: `full_composition.mid`, `tracks/<part>.mid`, `variations/<name>.mid` or `score.musicxml`;
2. score-only kinds (tempo_change, overlap_truncated, percussion_track, microtiming, controllers, velocities,
   chord_symbol, legato, top_voice_accent) never under a `.mid` target; MIDI-only kinds (same_pitch_overlap,
   muted_track) never under `score.musicxml`;
3. a same_pitch_overlap item names a note-on of its pitch at its tick in its own file; a key_change item of a MIDI file a
   key signature at its tick in that file;
4. the item counts per target add up to `total`.
