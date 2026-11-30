# Research: MG-158 MGL decompiler

## R-158-1 Exact-note fallback instead of inference
- **Decision**: notes and controller events become MG-155 exact-note directives; no engine, theme or motif inference.
- **Rationale**: the acceptance is an exact roundtrip; inferring generative intent from notes is lossy by nature and would need
  heuristics (or learned models, which are out of scope). Decompilers for other languages likewise fall back to the lowest
  faithful form when a higher-level construct cannot be proven.
- **Alternatives**: infer themes by repetition (rejected for this feature; possible later as an optional, reported analysis).

## R-158-2 Tuplet durations
- **Decision**: express `ticks/(4·PPQ)` exactly; non-power-of-two denominators become tuplets `A:N` (A odd factor, N largest power of two below A).
- **Rationale**: Standard MIDI File timing is integer ticks per quarter note (SMF 1.0 specification, "division"); every tick count is a
  rational multiple of a whole note, and MGL's tuplet ratio covers any odd factor exactly.

## R-158-3 Unsupported MIDI expressive events
- **Decision**: channel pressure, polyphonic key pressure and mid-track program changes are reported with counts, not encoded.
- **Rationale**: MGL v1 patches express notes, CC and pitch bend only (contract §9.4). The MIDI 1.0 specification defines these
  messages as channel voice messages; dropping them silently would violate the honesty principle.

Provenance: standard data conversion; no novel technique claimed; no external code or data.
