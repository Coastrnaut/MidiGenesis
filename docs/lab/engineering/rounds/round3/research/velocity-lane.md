# Research notes: MG-423 Velocity lane

Sources: S614, S615 (docs/lab/engineering/research/sources.json). Paraphrased; design inputs only.

| Source | What it says (paraphrase) | Design hypothesis | Alternatives considered | Test |
|---|---|---|---|---|
| S614 Ableton Live 12 manual 10.5.12 | Velocity markers in a lane under the notes; group drags; typed values and key steps; Ramp Start/End spacing notes evenly; drawing velocities along a line | Lane aligned with the note grid, group drags, ramp gesture, keyboard steps | Inspector-only editing; index-even ramps; colour-only display | `core.pianoroll_velocity`, `test_velocity_lane` |
| S615 Logic Pro X help "Edit note velocity in the Piano Roll Editor" | Help tag while dragging; note heard as it changes (MIDI out); group keeps differences and stops at a limit; modifier for per-note limits or equal values | Keep differences by default, Alt for per-note limits, audition at each change | Always per-note clamping; no audition | Group/per-note drags, audition sequences |

Design notes (project decisions):

- Velocity range 1..127 (velocity 0 is a note-off in MIDI and is excluded by the song model), unlike S615's 0..127.
- Ramps interpolate by note start time (not by index as in S614) and round the resulting value half away from zero;
  a fixed four-note crescendo 40..100 gives 40, 60, 80, 100.
- One new edit kind (VelocityValues, explicit per-note values) through the roll's single edit path; the MG-414
  uniform +-8 velocity keys of the roll are unchanged.
- Audition uses the MG-416 AuditionOutput seam (in the studio: the MG-421 TransportAuditionOutput to the MG-520 key
  auditioner); tests use a recording output only.

## Limits

- No listening or human evaluation; automated tests only.
