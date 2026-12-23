# Research: MG-4064

## R1 Octave clefs

- Decision: refuse any `V:` word that ends in `+8` or `-8`, with or without `clef=`, whatever the case.
- Rationale: ABC 2.1 §4.6 allows the clef name without `clef=` and treats `treble-8` as sounding an octave lower. The
  MG-1600 contract refuses octave and transpose settings, and `clef=treble-8` and `K:C treble-8` are refused today. A
  refusal names the line and never guesses a pitch.
- Alternatives: carry the octave (shift the notes): a new capability, needs a new contract; left for a later feature.
  Accept with a note: the notes would still be wrong.

## R2 Header places

- Decision: keep a SourcePlace for the M:, Q:, K: fields (the line and column of the field) and for the note list's
  "/meter", "/tempo", "/key"; when the plan header check refuses ("/meters/...", "/tempos/...", "/key..."), the import's
  existing place lookup maps the path to that place, as it already does for tracks and notes.
- Rationale: reuses the import's addPlace step; the message keeps its text and gains the place.
- Alternatives: re-check the metre in the reader (duplicates the plan's rule).

## R3 Size before read

- Decision: in cmdImport, read the file size first; above LoadLimits::maxBytes (1 MiB) refuse with the import's message
  "the input is <n> bytes; limit is 1048576" (mgl.schema.too_large), exit 4 (validation), before readInput.
- Rationale: same message and code as today, only earlier; mirrors planSizeOk used by validate and format.
- Alternatives: lower readInput's 16 MiB cap for all commands (changes other commands).
