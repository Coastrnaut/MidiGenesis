# Research: MG-2478

## R1 Isolation by material, not by muting
- Decision: each side is a song holding only the row's notes.
- Rationale: isolation then holds through play, switch, loop and stop with no mute state to keep (FR-003); the A/B controller keeps instrument, volume and pan equal on both sides (ab_audition_controller.h:2-4).
- Alternatives: solo the track and mute other notes in the full song (other notes of the same track would still sound); rejected.

## R2 Absent side
- Decision: the present side's track header with no notes.
- Rationale: both sides then have the same part, so the pair prepares as usual and the absent side is silent.

## R3 External MIDI output
- Decision: same material, no loop (`setLoopRegion` refuses with ab.loop_external, ab_audition_controller.cpp:297); start bar only.

## R4 One sound source
- Decision: `StudioShell::cancelAuditions()` before the dialog's load, as the Compare dock and finding audition cancel each other (studio_shell.cpp:1452-1453).
