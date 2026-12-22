# Research: MG-3313

- **Decision**: a `usageReported` flag beside the counts, defaulting to false. **Rationale**: matches
  `ai::TokenUsage::reported`, `ws::Settlement::usageKnown` and `PlanProvenance::usageReported`; a default of false makes
  a record built without usage honest by construction. **Alternatives**: `std::optional` counts (two flags that could
  disagree; rejected); default true (keeps the silent zero; rejected).
- **Decision**: null counts plus `reported:false` in the row. **Rationale**: same keys on every row. **Alternative**:
  omit the keys (readers that index the key would see a missing key; rejected).
- **Readers checked**: `analysis/corpus.cpp` copies `usage.input_tokens` through as JSON (null stays null); the NE5 oracle
  (`tests/oracles/ne5/q10_*`) does not read usage; `usage.tsv` already writes `-` (`usageRow`).
