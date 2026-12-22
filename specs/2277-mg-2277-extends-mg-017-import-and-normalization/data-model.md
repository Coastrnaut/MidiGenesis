# Data Model: MG-2277

- **NotationCorrection**: `key` optional KeySignature (tonic 0..11, scale known to the theory library); `meter` optional
  numerator (1..64) and denominator (power of two, 1..64, dividing 4 x PPQ).
- **CorrectionOutcome**: `applied` (true when the song now carries the correction, also when nothing needed changing),
  `changed` (false for a correction that changes nothing), `code` (empty, `notation.bad_key`, `notation.bad_meter` or
  `notation.would_move`), `reason` (one plain sentence when refused), `changes` (plain lines: what changed, re-anchored
  items, and that chord labels follow the import).
- Invariants after any call: every note, every tempo change and every chord event equal the input; on refusal the whole
  song equals the input.
