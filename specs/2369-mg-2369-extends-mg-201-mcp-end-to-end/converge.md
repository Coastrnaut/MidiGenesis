# Outside converge: MG-2369 (one validation result on the command line and over MCP; paging shows each bar once)
Date: 2026-12-24. Commit: fc642405e1 (gate 2, MG-1807 run 20261224T082002Z). Batch: batch-02 (outside reader, decision 446, dialogue A, A3; group-brief 5b).
Outcome: converged
`mgl validate --json` writes the MCP `mgl.validate` diagnostic shape with the same 100 cap, and both routes and the three pagers are compared over the corpus, with planted faults, in tests that passed in the gate. Note: MG-2238 later added a quote to the stderr text of `mgl validate`; that is MG-2238's own change, kept out of this JSON, not a change by MG-2369.

| Item | (a) Caller from a product entry point | (b) Gate test (labels, result) | (c) Promise texts, checked by | Gap |
|---|---|---|---|---|
| FR-001 | `midigenesis mgl validate PLAN --json` src/cli/main.cpp:3716 -> src/cli/mgl_cli.cpp:1417 `runMglCommand` -> :1484 `cmdValidate` -> :431 `validateDiagnosticsJson` :207-222; MCP side `midigenesis-mcp` src/mcp/main.cpp:221 -> src/mcp/tool_registry.cpp:433 -> src/mcp/tools/mgl_tools.cpp:717 `mgl.validate` | backlog.r8_096.ac01 (tier_gate, Passed); tests/mcp/validate_page_parity_check.cpp:114 (compact dumps equal), :122 (at least 50 sources) | none | none |
| FR-001a | `--lint` keeps `lintReportJson` mgl_cli.cpp:452-454; `--value-ranges` refused with --json :388; `--brief` joins the same list :397-421 | backlog.r8_096.ac01 (Passed) compares plain `--json`; cli.mgl_validate_quote (tier_gate, Passed) tests/cli/mgl_validate_quote.cmake:18 lint JSON keeps its own shape | none | none |
| FR-002 | `boundDiagnostics(ds, 100)` mgl_cli.cpp:208 | backlog.r8_096.ac01 (Passed); :119 (list ends with mgl.too_many_diagnostics), :124 (101 on both routes) | none | none |
| FR-003 | exit code path unchanged mgl_cli.cpp:435-440; other commands keep `diagnosticsJson` (:187, compile :820) | backlog.r8_096.ac01 (Passed) :115 (exit 0 exactly when ok); cli.mgl_compile_a/_b/_semantic_error (tier_gate, Passed); unit.r6_mcp_validate_matches_cli (tier_gate, Passed) | none | none |
| FR-004 | MCP tool unchanged mgl_tools.cpp:714-730 | mcp.tool_catalog_current, mcp.stdio_legacy, mcp.stdio_modern (tier_gate, Passed) | none | none |
| FR-005 | test of the product routes above | backlog.r8_096.ac01 (Passed); planted MG-201 shape :116, :125; corpus tests/mcp/CMakeLists.txt:243-245 | "planted shape caught" printed :130 | none |
| FR-006 | `midigenesis-mcp` -> tool_registry.cpp:436 -> src/mcp/tools/inspection_tools.cpp:547 `score.sections`, :570 `score.notes`, :583 `score.harmony` | backlog.r8_096.ac02 (tier_gate, Passed); :195 (each item once at every limit), :219 (window items in their bars), :224, :230, :259 (planted repeat and skip pagers caught) | none | none |
| FR-007 | no new tool or option (registry and option sets unchanged, mgl_cli.cpp:1480-1481) | mcp.tool_catalog_current (tier_gate, Passed) | none | none |
| SC-001 | as FR-001 | backlog.r8_096.ac01 (Passed) :114 for every compared source | none | none |
| SC-002 | as FR-006 | backlog.r8_096.ac02 (Passed) :195, :219, :224 | none | none |
| SC-003 | as FR-005/FR-006 | backlog.r8_096.ac01 :125 and ac02 :259 (both Passed) | none | none |
| SC-004 | MCP goldens | mcp.stdio_legacy, mcp.stdio_modern, mcp.tool_catalog_current, mcp.end_to_end, mcp.ws_stdio_flow (tier_gate, Passed) | none | none |

## Gaps
None.
