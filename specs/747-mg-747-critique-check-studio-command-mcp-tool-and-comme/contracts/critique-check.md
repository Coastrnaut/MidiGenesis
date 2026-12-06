# Contract: critique check (MG-747)

## studio critique check
`midigenesis_ws studio critique check --critique FILE (--facts FILE [--facts-song ID] | --input SONG) --json`

result: `{schema: "mg.critique.check/1", outcome, counts, statements, matches, marked, facts_source, facts?}`
Exit: 0 completed (any outcome); 2 `studio.usage.critique_check` (no or two fact sources, file > 1 MiB, unknown
--facts-song); 3 `studio.io.critique` / `studio.io.facts`; 4 `studio.parse.critique` / `studio.parse.facts`; a song
input keeps its own load codes (4 parse, 5 validation). Read-only; batchable through `studio run --script`.

## MCP evaluate.critique_support (client name evaluate_critique_support)
in: `{critique: string, facts?: object, project_id?/candidate_id? (target)}`; out: `{outcome, counts, statements,
matches, marked, facts_source}`; read-only, capability score.read; in no role tool set.

## Critic report additions
`commentary_check: {state, counts, outcome, matches, marked, reason}` when commentary is non-empty;
`diff_check: [{change, counts, labels}]` when a diff was accepted. `studio critique run` payload:
`commentary_check: {supported, contradicted, unsupported, not_checkable}` when checked.
