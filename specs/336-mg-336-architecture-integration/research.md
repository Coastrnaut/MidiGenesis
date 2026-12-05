# Research: MG-336 Architecture integration

## R1 - Rule engine

- **Decision**: Reuse the MG-143 checker (include, transitive link and construct rules, ADR citation) instead of a
  new tool; add rules and an ADR.
- **Rationale**: One governance test (`governance.architecture`) already gates every batch.

## R2 - Single authority evidence

- **Decision**: Two complementary checks: (a) construct rules that forbid the store's write operations and the
  database/lock opens outside allow-listed files; (b) an inventory of edit paths checked against the tree and the
  service's change kinds.
- **Rationale**: (a) catches a second writer; (b) catches an undocumented edit path or a removed entry point. S596
  (architecture fitness functions) frames such checks as automated, objective tests of architectural
  characteristics run in the pipeline.
- **Alternatives**: Code review only (rejected: not repeatable); runtime tracing (rejected: needs every path
  exercised).

## R3 - Historical gates

- **Decision**: Reuse MG-578 `governance.round3_migration` (MG-001..301 preserved vs 2aa68f9) and MG-137
  `governance.baseline_integrity`; MG-336 records their results.

## Sources

S596. Note: docs/round3/research/mg-336-architecture-integration.md.
