# Research: MG-442 Arrangement templates

## R1 Whole-section rearrangement carries all material (S620, S481)

- **Decision**: A template section receives everything owned by its source section: notes, controller events, chords and key context, on every track.
- **Rationale**: Logic Pro's arrangement markers (S620) move or copy all regions, markers and automation points of a section together; Live's time commands (S481) act on all tracks. Rearranging only notes would desynchronise harmony and controllers.
- **Alternatives**: Per-track rearrangement. Rejected for this feature: section editing per track already exists (MG-437 policy) and templates describe whole-song form.

## R2 Locked tracks block rearrangement (S620)

- **Decision**: Fail closed: list the locks the alternative would break and refuse to store it.
- **Rationale**: S620 tells users to unlock locked tracks before editing arrangement markers; MidiGenesis enforces the same rule mechanically (workspace lock check on every version).
- **Alternatives**: Skipping locked tracks silently. Rejected: hidden partial results.

## R3 Alternatives, not overwrite (S322)

- **Decision**: The adapted song is a new alternative branch (workspace) or a new file (legacy); the original stays.
- **Rationale**: Logic Pro project alternatives (S322) keep named variants of a project without losing the original; the Round 3 decision (autocreator section 5) keeps alternatives as branches.
- **Alternatives**: Applying the template as an undoable edit of the open song. Rejected by the acceptance gate (no overwrite).

## R4 Source matching

- **Decision**: Same section type (cycling through occurrences), else closest energy target (earliest on ties), else the whole song.
- **Rationale**: Deterministic, explainable in one line per section in the preview; uses only stored plan data.
- **Alternatives**: Similarity by note content. Rejected: opaque and not needed for the acceptance gate.
