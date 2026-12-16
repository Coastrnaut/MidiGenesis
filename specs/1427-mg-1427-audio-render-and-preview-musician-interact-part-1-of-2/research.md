# Research: Loop a passage with one lead-in, and try it in another key

## R1 Passes

- Decision: pass 1 = [lead-in start, lead-out end); pass n > 1 = [region start, lead-out end).
- Rationale: the acceptance text limits only the lead-in.

## R2 Notes held into a pass

- Decision: a pass plays only notes that start inside it.
- Rationale: a transport that jumps to a position does not start a note that began earlier. Cutting a slice from one long render
  would let it sound.
- Consequence: pass 1 and the later passes are rendered from two reduced copies; later passes repeat the same samples.
- A note that starts in the lead-in and sounds into the region therefore sounds in pass 1 at its written pitch and not in later
  passes.

## R3 Exact length

- Decision: frame count = round(seconds x sample rate) of the pass; shorter sound is filled with silence, longer sound is cut.
- Rationale: passes must join on the bar line.

## R4 Percussion

- Decision: MIDI channel 10 (index 9) and tracks with the role drums are not shifted, the rule of the built-in synth.

## R5 Limits

- Decision: at most 24 semitones either way, 1 to 64 passes, and the synth's bound of 30 minutes for the whole file.
