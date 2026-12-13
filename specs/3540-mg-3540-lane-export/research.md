# Research: Lane export

## R1 Reuse of the MIDI writer

- Decision: The lanes become tracks of a temporary copy of the song, which the production export (MG-295) writes as song file, stems and `stems.json`.
- Rationale: Tempo, metre, key, markers and the rule for overlapping notes stay the same everywhere.
- Alternatives considered: An own writer: a second place for the same rules.

## R2 What a type 1 file can hold

- Decision: The file format allows 65,535 tracks; channels number 1 to 16 and are a field of each event, not of the track.
- Rationale: So 30 tracks on one channel are valid; a DAW track stands alone.
- Alternatives considered: One file per lane: 26 files to drag.
