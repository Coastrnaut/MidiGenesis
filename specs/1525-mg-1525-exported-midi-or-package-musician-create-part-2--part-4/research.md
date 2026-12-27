# Research: MG-1525

## R1 What makes items of the two writers
- Decision: kinds read from the writers in src/export/package.cpp: the score writer makes tempo_change, overlap_truncated,
  percussion_track, microtiming, controllers, velocities, chord_symbol, legato, top_voice_accent and key_change; the MIDI
  reports give same_pitch_overlap and key_change; muted_track is added for full_composition.mid.
- Rationale: the spec's per-file kind lists follow from these; key_change is the only shared kind.

## R2 How to prove an item belongs to its file
- Decision: read each written MIDI file back (readSmf) and look for the note-on of each same_pitch_overlap item (part
  file: its only note track; full file: the track with the item's track name) and a key signature at each key_change tick.
- Rationale: compares the report with the bytes the musician opens.
- Alternatives: compare with the in-memory SmfExportReport (would not catch a wrong target name).

## R3 Planted song
- Decision: a 2-bar song in D dorian (key_change in the MIDI files), a bass part with two overlapping notes of one pitch
  (same_pitch_overlap) and a pad part with CC7 events (controllers in the score).
