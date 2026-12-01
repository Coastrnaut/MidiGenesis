# Data model: MG-515

| Entity | Fields | Rules |
|---|---|---|
| GmProgram | program 0..127, name, family 0..15, familyName | family = program / 8; names from `gmProgramName` |
| PitchPreviewRequest | program 0..127, channel 0..15, pitch 0..127, velocity 1..127 (clamped), lengthTicks 1..3840 | refusals: preview.bad_program, preview.bad_channel, preview.bad_pitch, preview.bad_length |
| Set instrument | track id, program | refusals: instrument.no_track, instrument.locked, instrument.drum_track (channel index 9), instrument.bad_program; changes only `Track::program` |

Search: words are split on whitespace and compared in lower case. Every word must be a substring of "name family". A single 1–3 digit word matches the 1-based number instead.
