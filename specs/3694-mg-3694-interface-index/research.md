# Research: MG-3694 interface index

## R1 Registries to reuse
- Decision: committed studio-action-audit.json (legacy, ia, mcp), parity-map.json (studio commands), chart parity
  JSON from `chart_cli_parity_check --print-json`, mg.match/1 via matcherOf/modeName, schema literals.
- Rationale: each is already kept current by its own check (r6_studio_action_audit, r6_cli_parity,
  mcp.chart_cli_parity); reading them reuses the generators as the lead asked.
- Alternatives: re-run the programs' --help here (duplicates MG-694's driver); link mg_mcp into mg_repo_check
  (widens the tool's link closure and the architecture allow-list).

## R2 Schema ids
- Decision: quoted `"mg.<lowercase name>/<digits>"` literals in src/**/*.{cpp,h} and include/**/*.h.
- Rationale: there is no schema registry; constants and inline writers both carry the literal. Python-only schemas are
  experiment formats, out of scope.

## R3 Owner derivation
- Decision: map, then registry field, then source header (schemas) or earliest spec code span (commands, tools), then
  implementing file header (studio commands). A prototype resolved 810 of 841 rows before the map; the rest go in the map.
- Alternatives: fully hand-edited owner list (840 lines to keep by hand); earliest plain-substring mention (matched
  common words such as `validate` in unrelated specs).

## R4 Output location
- Decision: tests/resources/generated/reference/interfaces/interface-index.json. A Markdown page there would count
  toward the 40-document cap (docs-count counts generated .md); JSON does not.

## R5 Matcher enumeration
- Decision: iterate MatchMode values from 0 while modeName gives a new name that matcherOf maps back to the same mode;
  out-of-range values fall back to an existing name, which ends the loop. No change to MG-3676 code.
