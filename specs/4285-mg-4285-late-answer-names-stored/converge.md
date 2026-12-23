# Analysis and convergence: MG-4285 (2026-12-23)

**Analyze**: 10 of 10 FR and 6 of 6 SC have a task; no conflict with the constitution. One finding, repaired: the first plan let only the merge
tool name a version that cannot be read back. Now one rule covers every storing tool (FR-008).

**Converge**: the state of the code, read (line numbers as on 4c41c8219a, before the merge of acc3e44409). Nothing was compiled or run. The faults themselves were also only read, not tried.

| Item | Where | Test |
|------|-------|------|
| FR-001 | `src/mcp/tool_registry.cpp:357`, :374 | `mcp.mg4285.late_answers`: search; late result; late refusal |
| FR-002 | `src/mcp/tool_registry.cpp:358` | `late_answers`: no time left, two tools |
| FR-003 | `src/mcp/tool_registry.cpp:374` | `late_answers`: slow reading tool, slow export; `test_mcp_fuzz` (old) |
| FR-004 | `src/mcp/tools/evolution_tools.cpp:516` | `late_answers`: the short limits on the way to the search that stops in time |
| FR-005 | no field and no limit changed | `mcp.stdio_modern`, `mcp.stdio_legacy` (old, hash of each tool; the hashes of the changed descriptions come at the merge) |
| FR-006 | `src/mcp/tool_registry.cpp:369`, :371, :377, :392 | `mcp.mg4285.stored_merge`, `mcp.mg4285.lost_answers`: size, form, error |
| FR-007 | `src/mcp/tool_registry.cpp:118`, :363 | `stored_merge`: a lost preview, a store that cannot be read; `lost_answers`: a patch that stores nothing |
| FR-008 | `src/mcp/tool_registry.cpp:381` | `stored_merge`: a save reported as failed; `lost_answers`: a tool that refuses after storing |
| FR-009 | `src/mcp/tool_registry.cpp:382` | `stored_merge`: the song moved |
| FR-010 | `src/mcp/tool_registry.cpp:70` to :143 | `stored_merge`, `lost_answers`: branch, song, candidate, session |
| SC-001, SC-002 | as FR-001, FR-002, FR-004 | `late_answers`: the ids against `candidate.list` |
| SC-003 | `planted-4285-late-answer-dropped.patch` and `planted-4285-stored-not-named-r2.patch` apply | open: not built |
| SC-004 | as FR-001, FR-006 | `stored_merge`: 4 of 4 |
| SC-005 | as FR-006 | every check of a named item in both tests |
| SC-006 | as FR-005 | `mcp.stdio_modern`, `mcp.stdio_legacy`, `cli.r6_toolsafety_audit` after both lists are made anew |
| Story 1, 1 and 2 | as FR-001, FR-004 | as there |
| Story 2, 1 to 3 | as FR-001, FR-002 | as there |
| Story 3, 1 | as FR-003 | as there |
| Story 4, 1 to 3 and 5 | as FR-001, FR-006, FR-007, FR-009 | as there |
| Story 4, 4 | as FR-008 | `lost_answers`: a copy of `song.propose` that refuses after storing; the draft of a whole song itself is only read |

**Gap**: no build and no run yet. T001 to T016 stay open until a log shows them. Not tested by an own case: `song.promote` (it shares the code of
`song.merge`), open projects and proposals as named items.
