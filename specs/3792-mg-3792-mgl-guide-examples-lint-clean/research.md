# Research: MG-3792

## R1 Example extraction
- Decision: the extraction of `core.mgl_validate_engine_preconditions` (fence line exactly "```mgl", block text starts with
  "MGL 1"), applied to the three documents, plus the example song file.
- Rationale: one shared definition of "complete example" across the checks; fragments cannot be linted.

## R2 Clean definition
- Decision: `lintPlan` findings empty and `rulesSkipped` empty.
- Rationale: an example with validation errors would skip the arrangement rules and could look clean while being broken.

## R3 Planted collision
- Decision: take the first clean example with a sustained harmony part (pad, strings, chords, piano engine track with a
  REGISTER) and add `TRACK PLANTED_PAD { ENGINE pad_voice_led; ROLE PAD; REGISTER <same band> }`; expect
  `lint.band.sustained_overlap` naming the planted track and the existing one.
- Alternative: a hand-written plan (rejected: the ask is a planted guide example).

## R4 Reference changes
- Decision (lead, reversible): the reference of prompt versions 1 to 3 stays byte-identical and its warnings are listed; a second,
  corrected reference with its own pin goes with prompt version 4 only.
- Alternative: re-pin the one reference (rejected: changes the bytes of every planner request).
