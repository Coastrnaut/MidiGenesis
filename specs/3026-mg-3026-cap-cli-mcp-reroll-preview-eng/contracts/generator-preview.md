# Contract: MCP tool generator.preview

Input: exactly generator.apply's input schema (same required fields).
Output: data-model.md. Side effect: ReadOnly; capability score.read; write class dry_run / nothing.
Errors: the same codes as apply (mcp.generator.region, mcp.generator.section_override, mcp.workspace.transaction_refused for a stale base revision, registry failures for an unknown strategy, mgl.tx.locked_track ...).
Guarantees: after the call, the session's candidate list, the project revision and every file are unchanged.

Tests (`mg_core_tests reroll_preview_check`, CTest `backlog.cap_3026.ac01_preview_lists_parameters_and_families`):
- case A, transaction route; case B, context route with context_section; case C, with guard_pad_bass. For each: preview, then apply with the same arguments; totals equal; each active parameter listed; the candidate count before == after the preview.
- refusals: locked region, stale base revision, unknown strategy: the same codes as apply.
- planted: (1) a reply with context_section removed from active_parameters; (2) a reply with added + 1; the checker function must reject both.
Stdio: `mcp.stdio` lists generator.preview in tools/list (catalog line added).
