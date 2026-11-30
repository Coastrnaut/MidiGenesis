# Research: MG-205 Melody specialist

## Decision 1: stepwise motion with gap-fill

- **Decision**: walks are mostly stepwise in scale degrees, with occasional leaps of 2..4 degrees followed by a step back.
- **Rationale**: the implication-realization account (S004) and its simplified two-factor reading (S005) describe proximity and reversal after large intervals. Gap-fill is used here as a generation rule, not as a perceptual claim.
- **Alternatives**: Markov sampling (would need a corpus; MG-241 owns constrained stochastic generation).

## Decision 2: score with the existing MG-225 expectancy model

- **Decision**: ranking uses the project's own expectancy model (mean over notes 2..n), the leap-recovery rate and a stable ending.
- **Rationale**: one explainable model across the project. Expectation is learned and probabilistic (S003, S006), so the score is a model estimate for ranking, not a quality claim.

## Decision 3: single-apex arcs and opposed contrasts

- **Decision**: arcs interpolate to one apex at 60-75% of the notes and descend to the tonic. Contrasts invert the overall direction and change density and register, and are filtered on measurable thresholds.
- **Rationale**: the thresholds make the "contrasting" requirement testable (contour correlation <= 0, density x1.5, centre >= 3 semitones).

## Decision 4: verify-then-return revision

- **Decision**: revision varies only free notes and verifies every constraint on each attempt. Static infeasibility is detected before the attempts and reported with its reason.
- **Rationale**: a revision must never silently violate a lock or the head motif. Explaining infeasibility is more useful than returning a near miss.

## Decision 5: motif replacement through MGL transactions

- **Decision**: candidates reach the score only as MG-159 replace_motif operations staged in MG-202.
- **Rationale**: re-tiling theme tracks and preserving locked notes is already defined there; the state adds approval and the lock invariant.
