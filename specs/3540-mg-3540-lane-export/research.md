# Research: Lane export

## R1 Reuse of the MIDI writer

- Decision: The lanes become tracks of a temporary copy of the song, which the usual writer turns into a file; program changes are taken out afterwards.
- Rationale: Tempo, metre, key, markers and the rule for overlapping notes stay the same everywhere.
- Alternatives considered: An own writer: a second place for the same rules.

## R2 What a type 1 file can hold

- Decision: The file format allows 65,535 tracks; channels number 1 to 16 and are a field of each event, not of the track.
- Rationale: So 30 tracks on one channel are valid; a DAW track stands alone.
- Alternatives considered: One file per lane: 26 files to drag.

## R3 More than 15 melodic tracks in a song plan

- Decision: Measured in the code: the only refusal is the channel assignment; a shared channel written by hand already compiles. Only the assignment rule changes, and only on request.
- Rationale: No stored song and no existing plan changes.
- Alternatives considered: Repeat channels for every long plan without a word: such a song would sound wrong on a General MIDI player without anybody noticing.
