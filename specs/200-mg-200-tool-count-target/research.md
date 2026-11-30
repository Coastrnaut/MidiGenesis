# Research: MG-200 Tool count target

Source: S075 (MCP specification 2026-07-28, tools page, accessed 2026-11-30): tools are discovered with `tools/list`; each has a
unique name, an input schema and optional output schema. Internal design otherwise.

## R1 - Counting rule

- Decision: report three numbers that are never summed: tool contracts (registry size), distinct operations (contracts minus
  variants), registered strategies per kind. The target (>= 100) is checked on generator strategies: each has its own id, version,
  parameter list with ranges and defaults, is listed by `engines.search` and `generator.describe`, and is run by `generator.run`
  with `strategy` and `params`.
- Rationale: the scope text allows "callable operations or independently parameterized registered strategies"; counting both
  together would double-count (a strategy is run through a tool).
- Alternatives: adding ~30 tools to reach 100 tool contracts - rejected as padding (the owner instruction is no padding); counting
  metrics - rejected (measurements, MG-275 owns their target).

## R2 - Aliases and schema inflation

- Decision: alias = equal input schema, output schema, capabilities and class (gate 0). Variant = same output schema, capabilities
  and class with input properties a strict subset of another tool's (reported, excluded from distinct operations). Schema
  inflation (one operation split into many tools by fixing a parameter) shows up as variants, which never count toward the target.
- Alternatives: comparing descriptions (fragile, wording changes).

## R3 - Measured state (2026-11-30, after MG-199)

70 tool contracts; 292 generator strategies (`engines.search` total); mutation operators and 5 crossover kinds
(`evolve.operators`); arrangement templates (`arrangement.templates`); 110 metrics (`metrics.catalog`). Target met by generator
strategies; no tool added.
