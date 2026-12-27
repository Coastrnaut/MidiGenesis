# Outside converge: MG-4285

date 2026-12-24
commit fc642405e1
batch batch-01
outcome gaps (1)

Entry chain E1 (midigenesis_mcp, stdio): `src/mcp/main.cpp:258` / `:269` `server.handleLine` -> `src/mcp/protocol/server.cpp:105` handleLine -> `:130` handle -> `:214` dispatch `tools/call` -> `:317` toolsCall (`:432` deadline from `toolBudget`) -> `:445` `registry_.call` -> `src/mcp/tool_registry.cpp:357` ToolRegistry::call.
Entry chain E2 (midigenesis_ws_mcp, one song, `--grant-merge`): `src/cli_ws/mcp_main.cpp:351` songWorkspace, `:389` `server.handleLine` -> same as E1 from server.cpp:105.
Tests call `McpServer::handle` (server.cpp:130) with the real registry (`tests/core_standalone/mcp_late_answer_check.cpp:49-68`), so the E1/E2 path below handle() is the one tested. Registration: `tests/mcp/CMakeLists.txt:194-201`.

| Item | (a) caller from entry point (file:line chain) | (b) gate test (name; labels; result) | (c) promise texts; checked? | Gap |
|------|------|------|------|------|
| FR-001 | E1/E2 -> tool_registry.cpp:378 `stores`; :395 timeout only when `!stores`; tool's own answer returned :402-420 | mcp.mg4285.late_answers; tier_gate; Passed (search :412-451, otherTools :453-490) | tool's own result/refusal; checked (`!refused`, `startsWith mcp.edit.`) | no |
| FR-002 | E1/E2 -> tool_registry.cpp:379 | mcp.mg4285.late_answers; tier_gate; Passed (:474-480, limit -1 for two tools) | "mcp.tool.timeout: the time limit was over before <tool> started; nothing was stored"; checked (prefix + "nothing was stored") | no |
| FR-003 | E1/E2 -> tool_registry.cpp:395 | mcp.mg4285.late_answers; tier_gate; Passed (:483-487); test_mcp_fuzz; tier_gate; Passed | "mcp.tool.timeout: tool exceeded its time budget; retry with a smaller request"; checked (exact text) | no |
| FR-004 | E1 -> registry :386 handler -> `src/mcp/tools/evolution_tools.cpp:474` deadline stop -> :535-536 timeout; :545 no_candidate | mcp.mg4285.late_answers; tier_gate; Passed (`unsaid == 0`, `after == before`) | "the time limit ended the search before a version was accepted; nothing was stored; retry with a smaller search"; checked ("nothing was stored"); `mcp.evolve.no_candidate` path not checked here | no |
| FR-005 | no field/limit change; tool list hashes | mcp.stdio_modern; tier_gate; Passed; mcp.stdio_legacy; tier_gate; Passed | n/a | no |
| FR-006 | E1/E2 -> tool_registry.cpp:381-385 `lost`; :390/:392 error, :397-398 size, :413 form; texts :152-155 | mcp.mg4285.stored_merge; tier_gate; Passed (4 losses :218-231); mcp.mg4285.lost_answers; tier_gate; Passed | "stored during this call: ...; do not send the call again"; checked via `honest()` :136-142 (also no "retry", no "request a smaller") | no |
| FR-007 | E1/E2 -> tool_registry.cpp:384 "nothing was stored"; :137 not known; server.cpp:455-459 private hold-back | mcp.mg4285.lost_answers (:290); mcp.mg4285.stored_merge (:253, :256-268); tier_gate; Passed | "nothing was stored" checked; "It is not known whether something was stored" (server.cpp) checked; registry text "it is not known whether something was stored: look before you send the call again" (:137) not checked by any test (the unreadable-store case is answered by server.cpp first) | no (note) |
| FR-008 | E1/E2 -> tool_registry.cpp:399-411 (own refusal + stored); :415-420 chart.patch "refused" | mcp.mg4285.stored_merge (:233-241 save reported failed); mcp.mg4285.kept_patch; tier_gate; Passed; mcp.mg4285.lost_answers | `ws.store.io: ... <token> ... do not send the call again`; checked | no |
| FR-009 | E1/E2 -> tool_registry.cpp:402-403 (nothing added when `storedSince` empty) | mcp.mg4285.stored_merge; tier_gate; Passed (:248-251 stale merge) | "ws.service.stale: ..." unchanged, no "stored during this call"; checked | no |
| FR-010 | E1/E2 -> tool_registry.cpp:73-121 keptItems, :140-145 version + revision token | mcp.mg4285.stored_merge, lost_answers, kept_patch; tier_gate; Passed | "branch main at version <v> (revision token <t>)", "session <id>", "kept candidate <id>"; checked; "proposal ... of song", "open project", ">20 ... and N more" (:127) not checked | no (note) |
| SC-001 | as FR-001/FR-004 | mcp.mg4285.late_answers; tier_gate; Passed (`named == after`, `named.size() > before.size()`) | n/a | no |
| SC-002 | as FR-002/FR-004 | mcp.mg4285.late_answers; tier_gate; Passed (`after == before`, `candidates == stored`) | n/a | no |
| SC-003 | planted patches in `C:/GIT/MidiGenesis-tmp/spec-handover/planted-4285-*.patch` (5 files) | none: no log of a build/run with the planted faults found (analysis says "open: not built") | n/a | **yes** |
| SC-004 | as FR-006 via E2 | mcp.mg4285.stored_merge; tier_gate; Passed (Time/Size/Form/Error loop) | revision token checked | no |
| SC-005 | as FR-006 | stored_merge, lost_answers, kept_patch; tier_gate; Passed (`!has(retry)` in `honest()`) | checked | no |
| SC-006 | tool lists | mcp.stdio_modern, mcp.stdio_legacy, cli.r6_toolsafety_audit; tier_gate; Passed | n/a | no |

## Gaps

1. SC-003: the planted faults (T008, T015, T020) were never built and run; no log shows T002/T005/T010/T011/T017 failing with them. Already listed as open tasks T008, T015, T020, so no Convergence phase was appended.

Notes (not gaps): `song.promote` has no own case (shares song.merge's path); the registry's own "not known" text, proposals/open projects as named items and the 20-item cap are not checked by a test.

## Earlier converge (author's, kept)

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
