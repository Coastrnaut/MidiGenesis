# Data model

- **ExpectancyInputs**: `pitch_before_previous` (0..127 or absent), `previous_pitch` (0..127), `pitch` (0..127).
- **Scored note**: index in the melody (from 1), tick, position (bar.beat.tick), pitch, note id, inputs, parts
  {proximity, registral_direction, intervallic_difference, registral_return}, total.
- **Explanation**: schema `mg.studio.melody_expectancy/1`, track index and name, model_inputs, notes, melody_notes,
  scored, outcome `explained` | `too_short`, note "model estimate, not a perceptual measurement".
