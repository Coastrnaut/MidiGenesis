# Research: Stale-reference scan of engineering docs and code comments

- **Decision**: Group table rows per file, class and reason, with a hit count; list fixed and noted hits one by one.
  **Rationale**: 11,000 single rows would hide the 30 that matter; lane D did the same.
  **Alternatives considered**: One row per hit: rejected for size.

- **Decision**: Comments that say "port of", "was", "former", "converted from", "replaces" and name a deleted script are records.
  **Rationale**: They state where the code came from, which stays true.
  **Alternatives considered**: Rewriting them as git-history notes: rejected, about 600 lines of churn without a wrong instruction among them.
