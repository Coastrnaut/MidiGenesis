# Research: MG-212 Expression specialist

## Decision 1: shapes

- **Decision**: six deterministic shapes: phrase arch, crescendo, diminuendo, metric accent, cadence ritardando and
  articulation contrast. Each is defined by an exact formula over the existing notes.
- **Rationale**: S026 (KTH rule system) models performance as rule-based deviations: phrase arches, final
  ritardando, and accents by metrical position. S027 (Todd) relates dynamics to phrase structure. Using exact rules
  keeps every change explainable and bounded. The constants (depth 16, quadratic delay, articulation thresholds) are
  original defaults, and no perceptual claim is made.
- **Alternatives**: random humanisation (rejected: the acceptance forbids arbitrary jitter); learned performance
  models (out of scope; no neural models).

## Decision 2: jitter measure

- **Decision**: count reversals of the residual after removing the per-metric-weight mean. A regular accent pattern
  is structure, not jitter, while zig-zags that do not follow the meter are jitter. The threshold is 6 velocity steps
  or max(2, PPQ/48) ticks, and a finding needs at least 0.25 of the onsets.
- **Rationale**: both smooth curves and accent patterns have few reversals after weight centring, while arbitrary
  per-note noise reverses about two thirds of the time. The measure is simple to recompute in an independent oracle.

## Decision 3: application path

- **Decision**: exact note directives (MG-155 `PATCH`) in a plan revision, compiled over the current score with its
  seed. This is the same path MG-202 uses when the proposal is approved.
- **Rationale**: the MGL transaction operations cannot change single notes. Patch clearing refuses to touch locked
  notes or chords, so those bars are excluded beforehand and the lock invariant double-checks the result.
- **Caveat**: recompiling regenerates notes from the plan. Outside the shaped bars, the dry run requires the result
  to equal the current score exactly. If the plan no longer reproduces the score (after earlier regenerations with
  other seeds), the candidate is dropped with that reason.

## Decision 4: catalog expression strategies

- **Decision**: the `ex_*` strategies (MG-248) are not used to generate notes here, because they draw their own base
  line and would replace the pitches. Their metric-weight scheme (3/2/1/0) is reused so that the definitions agree.

## Sources

S026 and S027 (register). No recordings or performer imitation.
