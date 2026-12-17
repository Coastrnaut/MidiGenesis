# Research: MG-3615 F08 parameter contracts

## R1 Where units come from
- Decision: one audited table keyed by parameter name, with "strategy.param" overrides; lookups by (strategy, param).
- Rationale: the F05 review found shared labels with different meanings; one table plus overrides is auditable.
- Alternatives: units in each StrategyInfo (rejected: touches ~290 registrations and generator code); inference from
  descriptions (rejected: the spec forbids inference from a label).

## R2 Which interfaces to compare
- Decision: registry run, checkParamValue, editPerformance (profiles), MCP policy schema vs applyPolicy.
- Rationale: these are every path by which a caller sets a parameter or policy value; CLI and MCP strategy calls go
  through the registry and checkParamValue.
- Alternatives: spawning the CLI and MCP servers (rejected: slower, same native checks underneath).

## R3 Fractions for integer parameters
- Decision: documented divergence (MG-621): user-facing checks refuse, the run truncates for historical fixture hashes.
- Rationale: changing run behaviour would change frozen fixture hashes (Principle IV).

## R4 Effect fixture (clarification 2026-12-17)
- Decision: per parameter, output fingerprints at minimum, default and maximum on the catalogue fixture input
  (seed 2026), verdict "changes output" / "no observable effect on the fixture" / "refused"; committed as
  tests/catalog/parameter-contracts.tsv and checked fresh by catalog.f08_params.
- Rationale: the ledger acceptance asks for "a fixture showing its effect"; a committed derived file is reviewable and
  stale copies fail, as with verification-matrix.json.
- Alternatives: musical-metric deltas (rejected: metrics are guards, not effects); only printing counts (rejected:
  no reviewable fixture).

## R5 Refusals leave no partial revision
- Decision: count policy refusals that touched the caller's scratch copy; chart morph discards the copy on refusal.
- Rationale: the native apply works on a caller-owned copy; the write path only runs after success.
