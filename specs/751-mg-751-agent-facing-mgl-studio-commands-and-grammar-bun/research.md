# Research: MG-751 agent-facing MGL studio commands

## R1 Source of the grammar output
- Decision: return the generator output (`mglGrammarEbnf`, `mglGrammarJsonText`), not a file read.
- Rationale: the committed files are generated from the same functions and a freshness test keeps them equal; reading
  files would need the repository at run time.
- Alternatives: read docs/mgl/grammar at run time (rejected: install layout has no docs).

## R2 Byte fuzz equivalence with the legacy command
- Decision: call the same `fuzzInputs` with the same seed and iteration count; compare cases, parsed, compiled, refused
  and finding count.
- Rationale: the legacy command prints those fields only; "same case results" means the same counts for the same seed.

## R3 Grammar and uniform fuzz size
- Decision: k = 1, `maxCases` = --cases, stability off.
- Rationale: the MG-726 campaign is coverage-driven; k = 1 keeps a studio call short; the full campaign stays in
  core.r6_mgl_grammar_fuzz.

## R4 Frozen mechanical repairer
- Decision: rules per level from the spec Clarifications, implemented once in mg_core (`mechanicalRepair`), used as the
  scripted reply of the R6-032 mock provider.
- Rationale: deterministic, no model, the information level is the only variable; the core function is reusable by
  experiments.
- Alternatives: a scripted reply file per plan (rejected: does not scale to seeded sets).

## R5 MCP tool and role subsets
- Decision: register `mgl.grammar` on the MCP server only; no role subset changes.
- Rationale: the in-app role subsets and their goldens stay unchanged; every subset stays at 20 tools or fewer.

## R6 Error codes
- Decision: `studio.usage.mgl_format`, `studio.usage.mgl_code`, `studio.usage.mgl_fuzz`, `studio.usage.mgl_file`,
  `studio.io.mgl`, `studio.parse.mgl`, `studio.validation.mgl`, `studio.provider.unavailable_in_cli` (refused, 7).
- Rationale: all map to existing classes through the studio prefix rules; no new exit code.
