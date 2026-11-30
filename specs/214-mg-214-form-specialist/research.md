# Research: MG-214 Form specialist

## Decision 1: Similarity measure

- **Decision**: transposition-invariant Jaccard over (bar index, tick offset, pitch minus section minimum) of pitched
  tracks, compared over the bars both sections share; drum tracks excluded.
- **Rationale**: section repetition as self-similarity of symbolic content (S028 measures novelty from a
  self-similarity matrix; we use the same idea on notes, not audio). Transposition invariance lets a transposed
  restatement count as related material (S017: return and development keep the thematic identity).
- **Alternatives**: pitch-class histograms (cannot tell a return from a reharmonized contrast); the registry metric
  `form.self_similarity_mean` (global, not per section pair).

## Decision 2: Theme return mechanism

- **Decision**: a plan revision that converts the track's reference-section notes into an MGL theme played in the
  reference and target sections; the planned engine stays in every other section through section overrides.
- **Rationale**: MGL engines are seeded per (track, section name), so regenerating the target section never restates
  the reference exactly; the MGL theme tiling is the language's exact recurrence mechanism (MG-153).
- **Alternatives**: seed search for the closest regeneration (no exact return guarantee, unbounded); copying notes by
  PATCH (not a transaction operation).
- **Limit**: monophonic reference material only; theme notes take the compiler's theme velocity.

## Decision 3: Development mechanism

- **Decision**: the MG-244 algorithmic-form strategies (`af_rondo`, `af_variation_set`, `af_arch`, `af_sonata`,
  `af_passacaglia`, `af_ground_bass`) through the registry, confirmed by an exact bar recurrence inside the section.
- **Rationale**: these strategies state, vary and return a figure (S017 development and recapitulation, simplified);
  their minimum of 5 bars and register needs are enforced by the strategies themselves.

## Decision 4: Climax

- **Decision**: the climax is the single section with the highest declared energy; the climax device changes section
  energies minimally (target to max(others) + 0.1, capped at 1, lowering sections above 0.9 only when needed).
- **Rationale**: the lead composer's energy curve (S062 narrative tension arc) is the plan's statement of intensity;
  measuring perceived climax would need audio or listener data (out of scope).

## Decision 5: Thresholds

- **Decision**: return >= 0.8, contrast <= 0.3, development in between; early climax before one third of the bars.
- **Rationale**: original documented defaults, reversible; not calibrated against listener data.
