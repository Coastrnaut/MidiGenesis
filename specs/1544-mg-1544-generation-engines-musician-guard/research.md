# Research: Pad and bass degeneracy guard

## R1. Detector windows
- Decision: runs by span and 8-bar windows with >= 2 starts.
- Rationale: matches the AC's two conditions; one sustained note is covered by the run rule.

## R2. Repair
- Decision: split notes longer than 2 bars, then alternate chord tones every 2 bars of a same-pitch run.
- Rationale: runs bounded by 2 bars satisfy both rules for any line with notes spread over the window; chord tones keep
  the harmony.

## R3. Pedal requests
- Decision: engine ids containing "pedal" or "drone".
- Rationale: those engines are the plan's way to ask for a pedal today (bass_pedal, drone_fifths).
