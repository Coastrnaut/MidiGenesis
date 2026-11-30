# Research: MG-220 Context compression

## Decision 1: Detail levels from features computed on the score

- **Decision**: one feature pass computes per-bar chords, note counts, registers and mean velocities. The summary then
  uses the most detailed level that fits the budget:
  - every bar;
  - runs of identical bars;
  - per-section aggregates.
- **Rationale**: the summary is deterministic and exact with respect to the score. Coarser levels are lossless
  aggregates of finer ones, such as sums, ranges and first-appearance chord lists. Long compositions with repeated
  sections compress well as runs.
- **Alternatives considered**:
  - learned or free-text summaries: not deterministic, and out of scope;
  - sampling bars: this would lose material without saying so.

## Decision 2: Identifiers are never dropped; refuse instead

- **Decision**: these identifiers are always present:
  - the lock lists, copied verbatim from the snapshot's lock summary;
  - the content revision;
  - section labels and track names;
  - motif names and identities;
  - constraint ids.

  If the identifiers do not fit the budget, the summary is refused with `orch.ctx.budget_too_small`.
- **Rationale**: the acceptance criterion is "no loss of lock/reference IDs". A silent truncation could hide locked
  material from a provider.
- **Alternatives considered**: truncating identifiers with a "more" marker. This would lose identifiers.

## Decision 3: Byte budget with a labelled token estimate

- **Decision**:
  - the budget is set in bytes of canonical JSON;
  - a token budget is converted to bytes at four bytes per token, and the conversion is labelled as an estimate;
  - actual usage is accounted from the provider's reported usage.
- **Rationale**: tokenizers differ by model. The project accounts budgets from the actual usage that providers report
  (S071). Prices and limits are not hard-coded (S074).
- **Alternatives considered**: shipping a tokenizer. This would add model-specific runtime parts, which is out of scope.

## Sources

S071 and S074, per the register map for MG-220.
