# Research: MG-4158

- **Decision**: the loop takes the starting song as an input; the CLI passes main's head.
  **Rationale**: the finding (revision_arms.cpp:125-127, studio_auto.cpp:771) is that the start is rebuilt; passing the
  song is the smallest change that keeps every edit, lock and setting. **Alternatives**: an option `--start plan|song`
  (rejected by AC-5: no recorded study needs the old start); re-applying the person's edits after the rebuild (cannot
  know which differences were edits).
- **Decision**: no MG-682 exception is needed. **Rationale**: `core.r6_revision_arms` (tests/orchestration/revision/
  revision_arms_check.cpp) checks determinism, distances, seeds, refusals and span hashes computed in the run; it has no
  recorded hash constant, and E29 (tests/r6/e29) has its own host loop, not orch::runArm. The test gives the seed 1 song
  as its start, which is its input, not a product option. **Alternatives**: keeping the old start as a named option for
  that test (only if a recorded hash depended on it; none does).
- **Decision**: resample takes the whole located part. **Rationale**: located repair already compiles the plan at the
  round seed and takes the located bars (src/mgl/transaction.cpp:316-376, regeneratePhrase); resample over the same bars
  would be the same arm. The whole part keeps the arms distinct and keeps every other part. **Alternatives**: whole song
  (loses the edits again); located bars (duplicates located repair).
- **Decision**: rounds that change locked music are refused `locked`, not the whole run. **Rationale**: research found
  every song with any region lock refused because the rebuilt song lost its locks; with the real start only a round that
  touches locked music can break a lock. The workspace commit still checks locks as a backstop.
- **Decision**: the plan match is canonical (`mgl::dumpCanonical`). **Rationale**: the same plan in another layout must
  match; any musical difference refuses. A hand edit detaches the plan (MG-328) but keeps it as a reference, so a
  hand-edited song still matches its plan.
- **Decision**: the draft is created from the read revision id. **Rationale**: `createBranch(name, kind, from)` accepts a
  revision id (include/midigenesis/workspace/service.h:305-307), so a concurrent change on main cannot be reverted.
