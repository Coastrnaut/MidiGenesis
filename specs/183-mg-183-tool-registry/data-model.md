# Data model: MG-183

- **SideEffect**: `read_only` | `candidate_write` | `project_mutation`.
- **Capability** (closed set): `mgl.read`, `score.read`, `catalog.read`, `workspace.session`, `candidate.write`, `project.mutate`.
- **ToolSpec**: `name` (rule D1, 1..64), `title` (1..80 bytes), `description` (1..1024 bytes, no C0 control characters or DEL),
  `version` (int ≥ 1), `inputSchema` (object root, closed, bounded), `outputSchema` (object root), `capabilities` (non-empty,
  unique, closed set), `sideEffect`, `handler` (function(args, context) → ToolOutcome).
- **ToolOutcome**: `structured` (JSON object), `isError` (bool), `text` (optional human summary; defaults to compact JSON).
- **ToolContext**: deadline (steady clock), `expired()`; workspace pointer added by MG-185.
- **ValidationIssue**: `path` (JSON pointer, "" for root), `message`; at most 20 per validation.
- **Registry export**: `{"schema":"midigenesis.mcp-tool-registry","version":1,"tools":[{name,title,description,version,
  sideEffect,capabilities,inputSchema,outputSchema,annotations}]}` sorted by name.
- **Annotations** (derived): `readOnlyHint`, `destructiveHint`, `idempotentHint`, `openWorldHint=false`.
