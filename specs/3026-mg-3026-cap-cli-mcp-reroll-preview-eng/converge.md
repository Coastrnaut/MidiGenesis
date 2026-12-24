# Outside converge: MG-3026 (MCP reroll preview, generator.preview)

Date: 2026-12-24 · Commit: fc642405e1 · Batch: batch-04 (outside converge, decision 446 A3, 5b)
Outcome: gaps · Gaps: 13

Nothing of this feature is in the tree: no `generator.preview` registration, no checkRerollArgs or preview() in
src/mcp/tools/generator_tools.cpp, no entry in src/mcp/write_class.cpp, no catalog line in
tests/fixtures/mcp/interop/tools.catalog.txt, no tests/core_standalone/reroll_preview_check.cpp, and no
`backlog.cap_3026.*` test in ctest-fc64-names.tsv (grep over src/, include/, tests/, tools/ for generator.preview,
reroll_preview and cap_3026 finds nothing). All tasks T001-T011 are open. generator.apply is unchanged (FR-008 holds
trivially, as nothing was added).

| Item | Caller from entry point | Gate test | User-facing text | Gap |
|---|---|---|---|---|
| FR-001 generator.preview read-only tool | not reached (tool not registered) | none | none | missing |
| FR-002 active parameters with origin | not reached | none | none | missing |
| FR-003 per-family counts, left-out counts | not reached | none | none | missing |
| FR-004 totals equal apply | not reached | none | none | missing |
| FR-005 apply's refusal codes | not reached | none | none | missing |
| FR-006 deterministic | not reached | none | none | missing |
| FR-007 read-only class, no role subset change | not reached (no write_class entry) | none | none | missing |
| FR-008 apply byte-identical; one catalog line | apply unchanged; catalog line absent | existing MCP catalog tests only | none | partial (catalog line missing) |
| FR-009 fixture-only tests | no test | none | none | missing |
| SC-001 totals equal apply | not reached | none | none | missing |
| SC-002 0 bytes change after preview | not reached | none | none | missing |
| SC-003 every active parameter listed | not reached | none | none | missing |
| SC-004 planted previews rejected | not reached | none | none | missing |

Gaps: the whole feature (T001-T011) is unbuilt. Convergence tasks appended to tasks.md (Phase 6).
