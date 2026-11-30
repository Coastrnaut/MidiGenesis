# Research: MG-254 Advanced generator composition

## Decision 1: Declarative stage list over a general graph language

- **Decision**: An ordered list of stages, each defining one named layer and referencing only earlier layers (a DAG by construction).
- **Rationale**: Validation and determinism are trivial (topological order = declared order); cycles are impossible; matches the functional decomposition of generation systems into melody, harmony, rhythm and arrangement functions described in the functional taxonomy (register S044) and the survey of composition paradigms (S043, S051) where hybrid systems chain methods.
- **Alternatives**: free graph with explicit edges (needs cycle detection, no gain); MGL syntax (MGL is a use-only module in this round; can wrap pipelines later).

## Decision 2: Stage-local random substreams

- **Decision**: `root.substream("pipeline:" + stageId)`.
- **Rationale**: Constitution II requires per-engine substreams; stage-id naming makes adding an unrelated stage harmless (tested property).
- **Alternatives**: one shared stream (adding a stage changes all later layers).

## Decision 3: Static typing of layers

- **Decision**: Two layer types (pitched, percussion) derived from the generate role and propagated; operations declare accepted types.
- **Rationale**: Percussion pitches are instrument keys; transposing them is a category error. Simple, exhaustive, testable.
- **Alternatives**: richer types (monophonic/polyphonic) were rejected as not needed by any operation in scope.

## Decision 4: Fail rather than clamp out-of-range pitches

- **Decision**: transpose/invert/sequence produce `pipeline.pitch_out_of_range`; `clamp_range` is the explicit way to fold.
- **Rationale**: silent clamping would break inverse identities and hide mistakes.

## Decision 5: Transactional apply on a copy

- **Decision**: mutate a copy and swap on success.
- **Rationale**: simplest correct transaction; the composition sizes are bounded (studio-sized documents).

## Sources

No new register entries. Design lineage: S043 (AI methods in algorithmic composition survey), S044 (functional
taxonomy of music generation systems), S051 (algorithmic composition paradigms). Motif transforms (inversion,
retrograde, augmentation) are textbook technique already credited in MG-223. No copied code or music.
