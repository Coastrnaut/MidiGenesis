# Research: MG-210 Counterpoint specialist

## Decision 1: rules and presets

- **Decision**: two presets, `species` (strict two-voice pedagogy: prepared strong-beat dissonance, stepwise weak-beat
  dissonance, no parallel perfects, no crossing) and `free` (looser), each field overridable.
- **Rationale**: the species rules are summarised in S001 (Fux, as edited by Mann); S002 (Huron) derives the
  avoidance of parallel perfects and crossings from auditory streaming, which is why crossings default to warnings.
  Numeric limits (spacing 19, run 3) are original defaults matching the MG-229 generator constants (`kMaxVertical`
  19, `kMaxSimilarRun` 3) so the review and the catalog agree; the ceilings 0.35 and 0.5 are original.
- **Alternatives**: a single fixed rule set (rejected: acceptance requires configurable constraints); hidden-fifth
  and cross-relation rules (deferred; not needed for the acceptance).

## Decision 2: voice separation

- **Decision**: continuity-based split of two-voice tracks, pairs of single-line tracks otherwise.
- **Rationale**: S061 (Huron, voice denumerability) supports tracking voices by pitch proximity in homogeneous
  timbres. Within one track, crossings are therefore only detectable where continuity demands them; between tracks
  they are exact. This limitation is stated in the docs.
- **Alternatives**: highest-note skyline (cannot express crossings at all).

## Decision 3: generation

- **Decision**: candidates come only from registered `counterpoint` and `canon` strategies (engine change and
  section regeneration in one MGL transaction) and are filtered by the same pair check as the review.
- **Rationale**: filtering exact measured properties keeps the guarantee verifiable; no generator is modified.

## Decision 4: metrics

- **Decision**: candidates report the registry metrics `voice.crossing_rate` and `voice.parallel_perfect_rate` of the
  dry-run score as descriptive context; the filter uses the specialist's own pair check.
- **Rationale**: registry metrics are whole-composition estimates and must not be scored as taste.

## Sources

S001, S002, S061 (register). No exercise, melody or artist style copied.
