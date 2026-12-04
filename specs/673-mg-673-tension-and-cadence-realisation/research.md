# Research: TENSION and CADENCE realisation (MG-673)

## R1 Which surface dimensions realise TENSION?
- Decision: density, register and dynamics (plus the MG-637 tension-tone share).
- Rationale: the product's narrative-energy model (MG-245, after Farbood 2012) already models energy through these
  three; the Round 6 prompt names them; the MG-637 step covers dynamics and pitch content only.
- Alternatives: tempo changes (rejected: global, affects every track and the time map); chord substitution (rejected:
  changes the declared harmony).

## R2 How to change density without breaking metre?
- Decision: thin by removing off-beat onset groups (never the bar's first onset or a strong beat); thicken by splitting
  long onset groups in two at the same pitch.
- Rationale: keeps the metrical frame and the harmony; deterministic with a seeded choice.
- Alternatives: reuse `thinByDensity` (rejected: evenly spaced, not metrical, and it cannot add notes).

## R3 How to change register without breaking harmony?
- Decision: octave moves of a seeded share of notes inside the track register.
- Rationale: pitch class unchanged, so chord fit and the cadence targets are preserved.
- Alternatives: transposition by steps (rejected: alters pitch classes).

## R4 How to flag declared-not-realised?
- Decision: reuse `mgl.compile.no_effect` warnings with explicit messages.
- Rationale: product-facing code already used for MG-637 no-effect directives; no catalogue or exit-code change.

## R5 Threshold
- Decision: Spearman rho >= 0.7 per song and seed (clarification Q1), components > 0.
