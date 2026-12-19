# Research: MG-1499 triplet variants audition

## R1 "Side by side"
- Decision: one audio, variant A, 1 s silence, variant B, with part start times.
- Rationale: sequential A/B is how takes are compared by ear; a simultaneous mix masks the difference. Both songs are
  also returned for players that switch between them.

## R2 Triplet lead
- Decision: snap each lead onset to the nearest of the three eighth-triplet positions of its beat (or the next beat's
  first position when nearer); ties to the earlier; collisions keep the earlier note and count the dropped one.
- Alternatives: proportional time stretch (changes the bar length); swing ratio (not triplets for every note).

## R3 Triplet percussion
- Decision: GM maracas (70) on channel 10, 3 notes per beat, 90/64/64 velocities, length one triplet.
- Rationale: a shaker sits apart from the kit's kick/snare/hat, so the triplet layer is audible over the straight beat.

## R4 Passage
- Decision: default first 8 bars (clipped to the song); cut and moved to tick 0 with the tempo and meter at its start.
- Rationale: short renders; a passage is how a musician compares feels.
