# Research: Four guards on lab candidates

## Where a duplicate is skipped

- **Decision**: after the second run and the validity checks, before the metrics.
- **Rationale**: a candidate must be valid before another one may stand for it; the metrics are the "evaluation".
- **Alternatives considered**: skipping seeds of strategies that MG-1262 calls seed-insensitive. Rejected: that measures only
  the default values and seeds 1 and 2; a sampled value can switch the random part on.

## Which one stays

- **Decision**: the first in enumeration order (the seed listed first in the brief).
- **Rationale**: it does not depend on the ranking, so it cannot favour a result.

## Recorded reports

- **Decision**: write the affected cycle reports again; keep the reviews as they are.
- **Rationale**: "listed once" is about these reports. Reviews are records of a decision; an id that was skipped now leads to
  the listed candidate. Counted before the change: 2 to 20 duplicates in six of the eight cycles.

## Factor

- **Decision**: an optional `factor` in the brief. **Alternatives considered**: guessing it from the hypothesis text.
  Rejected: a guess can be wrong without anyone noticing.
