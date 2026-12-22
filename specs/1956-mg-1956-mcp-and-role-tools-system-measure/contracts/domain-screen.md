# Contract: domain screen (library, mg_mcp)

- `buildDomain(name, schema, required, screenSeed, tool, seedBase)` -> ParameterDomain per research R4 and the spec
  table.
- `buildCombinations(domains, limit = 100000)` -> CombinationSet: full product when product <= limit, else pairwise.
- `screenTools(tools, check, options)` -> ScreenReport. `check(tool, args, output)` returns an optional reason; a
  reason is a collision. Every collision and every failed call is listed; verdict "pass" only with 0 of each.
- Report statement: "Bounded-domain screen (q9-rule-v2 section 9 domains) with the caller's collision check; a pass
  says only that this check flagged none of the outputs. Continuous or unbounded parameters are never covered
  exhaustively."
- No provider, network, file or workspace write.
