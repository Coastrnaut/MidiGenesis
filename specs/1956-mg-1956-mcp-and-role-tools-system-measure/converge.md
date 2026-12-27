# Outside converge: MG-1956 (bounded-domain screen of the role tools)

Date 2026-12-24. Commit fc642405e1. Batch batch-04 (outside converge, decision 446 A3, 5b).
Outcome: gaps. Gaps: 1 (no product entry point).

S = src/mcp/tools/domain_screen.cpp. Gate test: `mcp.role_tools_domain_screen` (labels tier_gate; Passed).
Product callers: none. No CLI command, MCP tool or studio window action calls buildDomain, buildCombinations or screenTools; the only caller
is tests/core_standalone/role_tools_domain_screen_check.cpp. The spec says so on purpose (Assumptions: "No CLI command, MCP tool or schema
literal is added in this feature; the report is a library result"; the real 9d run waits on research's 9c matcher and list R).

| Item | Caller from entry point | Gate test | User-facing text | Gap |
|---|---|---|---|---|
| FR-001 | S:124 buildDomain, S:201 buildDomains; not reached from a product entry point | mcp.role_tools_domain_screen (Passed) | - | not reached |
| FR-002 | S:124 (exhaustive flag, not covered notes); not reached | mcp.role_tools_domain_screen (Passed) | report statement of what was not covered (library JSON; checked by the test) | not reached |
| FR-003 | S:211 buildCombinations (full product or pairwise, S:239); not reached | mcp.role_tools_domain_screen (Passed) | - | not reached |
| FR-004 | S:211-250 deterministic greedy pairwise; not reached | mcp.role_tools_domain_screen (Passed) | - | not reached |
| FR-005 | S:322 screenTools, handlers offline, caller's check; not reached | mcp.role_tools_domain_screen (one real role tool from mcp::buildRoleClientTools) (Passed) | - | not reached |
| FR-006 | S:322-356 every collision and failed call, counts per range; not reached | mcp.role_tools_domain_screen (Passed) | - | not reached |
| FR-007 | S:357-359 verdict pass/fail/incomplete; not reached | mcp.role_tools_domain_screen (Passed) | verdict word in the report JSON (S:366; checked) | not reached |
| FR-008 | screen seed in the report; not reached | mcp.role_tools_domain_screen (byte-identical rerun) (Passed) | - | not reached |
| FR-009 | test itself | mcp.role_tools_domain_screen (Passed), incl. "planted first-only screen: caught" | - | none |
| SC-001 | as FR-001 | mcp.role_tools_domain_screen (Passed) | - | (FR-001) |
| SC-002 | as FR-003/FR-004 | mcp.role_tools_domain_screen (Passed) | - | (FR-003) |
| SC-003 | as FR-006 | mcp.role_tools_domain_screen (Passed) | - | (FR-006) |
| SC-004 | as FR-008 | mcp.role_tools_domain_screen (Passed) | - | (FR-008) |

Gaps:
1. The screen is a library with no product caller (all FR-001..FR-008). This is what the spec asks for (library result; the real 9d run is a
   later id that also needs research's matcher), so no Convergence task was appended to tasks.md; the lead decides whether the later id
   carries the entry point. Every FR and SC is otherwise met and proved by a gated, passing test.
