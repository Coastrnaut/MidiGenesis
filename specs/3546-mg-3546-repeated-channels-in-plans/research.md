# Research: Repeated channels in song plans

## R1 What stops a plan with more than 15 melodic tracks

- Decision: Change only the channel assignment. Nothing else refuses such a song: two tracks with the same channel written by hand compile today.
- Rationale: The MIDI file has one track per part; a channel matters only to a synthesizer that plays the whole file.
- Alternatives considered: A second MIDI port per group of 16 channels. The file would need port events, and what each DAW makes of them is unknown here.

## R2 On request only

- Decision: The plan asks with one line.
- Rationale: Without it such a song would sound wrong on a General MIDI player and nobody would notice. All older plans stay as they are.
- Alternatives considered: A command option. The plan would then depend on how it is called, and an AI that writes plans could not ask for it.

## R3 One warning

- Decision: Reuse `mgl.arr.channel_conflict` once, at the first track that gets a repeated channel. Conflicts between channels written by hand are reported as before.
- Rationale: 15 equal warnings hide the others, and a new code would say the same thing.

## R4 The word is not reserved

- Decision: CHANNELS is read as a statement only at the start of a statement, as GENRE is.
- Rationale: A new reserved word would break plans that use it as a name; the version rules call that a breaking change.
