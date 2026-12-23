# Analysis and convergence: MG-4285 (2026-12-23)

**Analyze**: 5 of 5 FR and 3 of 3 SC have a task; no conflict with the constitution; no finding.

**Converge**: the state of the code, read. Nothing was compiled or run. The fault itself was also only read, not tried.

| Item | Where | Test (`mcp.mg4285.late_answers` unless named) |
|------|-------|------|
| FR-001 | `src/mcp/tool_registry.cpp:276`, :287 | search; late result; late refusal |
| FR-002 | `src/mcp/tool_registry.cpp:277` | no time left, two tools |
| FR-003 | `src/mcp/tool_registry.cpp:287` | slow reading tool, slow export; `test_mcp_fuzz` (old) |
| FR-004 | `src/mcp/tools/evolution_tools.cpp:515` | the short limits on the way to the search that stops in time |
| FR-005 | no schema, description or limit changed | `mcp.stdio_modern`, `mcp.stdio_legacy` (old, hash of each tool) |
| SC-001 | as FR-001 | search: the named ids and `candidate.list` are the same set |
| SC-002 | as FR-002, FR-004 | after each refusal `candidate.list` is unchanged |
| SC-003 | `planted-4285-late-answer-dropped.patch` applies | open: not built |
| Story 1, 1 and 2 | as FR-001, FR-004 | search |
| Story 2, 1 to 3 | as FR-001, FR-002 | late result; late refusal; no time left |
| Story 3, 1 | as FR-003 | slow reading tool, slow export |

**Gap**: no build and no run yet. T001 to T009 stay open until a log shows them.

**Outside this feature, for the lead**: an answer over 256 KiB (`mcp.inspect.too_large`), an answer that does not fit its schema
(`mcp.tool.bad_output`) and an unexpected error inside a tool (`mcp.tool.internal_error`) can hide a stored candidate in the same way.
