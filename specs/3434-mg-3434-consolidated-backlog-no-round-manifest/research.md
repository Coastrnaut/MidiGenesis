# Research: MG-3434

- **Decision**: declare backlog records with a top-level `backlog` block {first_id, count, plan}.
  **Rationale**: the validator needs a declared total; round blocks must stop growing. **Alternatives**: keep raising
  `round8.new_count` (rejected: the Round 8 record would keep claiming backlog ids); a `round9` block (rejected: the
  backlog is not a round).
- **Decision**: close Round 8 at a fixed id, MG-1286 (`kFourDigitPlanLast`). **Rationale**: entries MG-1143..MG-1286 sit in
  the backlog plan file, so the plan file cannot mark the boundary. **Alternatives**: read the boundary from the
  ledger (rejected: roundCfg is also used on planted ledgers; a constant is simpler and the round is closed).
- **Decision**: cut the Round 8 manifest to its first 287 records byte for byte, not regenerated. **Rationale**: AC-2
  asks for the real Round 8 records; `extend --round 8 --check-manifest` then confirms they equal the plan-derived
  records.
- **Decision**: allocate builds the record with the plan record builder (as `extend` does) and no longer runs the
  round record pass. **Rationale**: same record content without touching round state.
