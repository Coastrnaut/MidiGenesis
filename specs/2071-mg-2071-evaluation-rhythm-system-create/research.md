# Research: MG-2071

## R1 Placement of the steps
- Decision: after groove/humanization and the MG-2024 shared-section copy, before lyrics, channel assignment and the final-chorus lift.
- Rationale: the groove (swing) never moves beat-2 snares or 32nd rolls placed afterwards; the shared-section copy would otherwise copy a roll from a section into a later section that may be the song's last one.
- Alternatives: inside the drum engines (rejected by the brief: shared engines untouched); before the groove (the swing would move odd 32nd onsets of the roll).

## R2 Swing ratio of the existing lo-fi groove
- Decision: keep swing_16th at 0.25; pin it.
- Rationale: applyGroove shifts the second sixteenth by offset 1/3 x amount 0.25 x step (120 ticks at 480 per beat) = 10 ticks; first/second = 130/110 = 1.18.
- Alternatives: raising the amount (no need; inside 1.1..1.3).

## R3 Roll shape
- Decision: 8 closed hats (GM 42) per beat on the 32nd grid, velocities 60 to 102 rising linearly, duration a 32nd minus nothing (beat/8).
- Rationale: the common trap transition roll; rising velocity is the usual build.
- Alternatives: triplet rolls (6 per beat), allowed by AC-1, not chosen for simplicity.

## R4 Late snare amount
- Decision: ticksPerBeat / 32 (15 ticks at 480).
- Rationale: about 25 ms at 74 BPM, the usual lazy-snare feel; clearly measurable and smaller than the swing shift.
