# Research: A single-track MIDI file for hardware

## R1 When one track is not enough

- A MIDI file ends a note by channel and key only. Readers end the earliest started note first. Two notes of one key on one channel that begin in one order and end in
  the other would swap their lengths.
- Decision: compute, per channel and key, what a reader gets; refuse when that differs from the song.
- Alternatives considered: shorten notes. Rejected: the text asks for the same notes.

## R2 Names

- Decision: keep the first track name (the title) and drop the others. One track has one name, and some old players show the last one they meet.

## R3 Order at one tick

- Decision: the writer's normal order (names, then program and controllers, then note ends, then note starts), tracks in song order.
