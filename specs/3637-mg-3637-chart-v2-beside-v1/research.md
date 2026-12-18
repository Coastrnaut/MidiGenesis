# Research: MG-3637

- **Decision**: role v2 = v1 median-distance term with each pair capped at O's pair distance (research option 2).
  **Rationale**: owner decision 158 names it the main candidate; it keeps v1's meaning and octave information and
  removes the gain above O (the lever behind the revoked 124-s002, 129-s009, 189-s008). **Alternatives**: the
  octave-invariant harmonic-overlap role (option 1) is a new construct needing its own validation, so it is a diagnostic.
- **Decision**: velocity credit = overlap of the candidate's P5..P95 with O's P5..P95 per lane, over 127.
  **Rationale**: "credit capped at the band" also refuses credit for ghosts below O's band and pins above it (research
  section 35: 3,112 notes raised to 127). **Alternatives**: min(span_C, span_O) caps width only and still rewards moving
  the span outside O's band; normalising by O's span changes v1's scale and makes deltas uninterpretable.
- **Decision**: missing lanes credit 0 and keep weight; eligibility frozen from O. **Rationale**: Codex §15 and eng
  §15 forbid redistributing missing weights and scoring missing activity as clean.
- **Decision**: clash = pitch-class interval class 1 only. **Rationale**: the strongest clash and unambiguous in funk
  harmony, where tritones in dominant chords are intended. **Alternatives**: {1, 6} would count intended dominants.
- **Decision**: definition frozen as embedded text plus SHA-256 pinned by a test. **Rationale**: research condition 1
  (frozen before computing), reproducible from the committed bytes.
- Research's four conditions (research-assessment-round3 §15): frozen before computing (hash), never tuned on blind
  answers (no data-driven parameter), version named (`mg.chart.v2/1`), agreement with v1 reported (per-title deltas
  here; corpus agreement in the later run).
