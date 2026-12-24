# MG-4554 converge record (first look by the builder, 2026-12-24)

Commit: feat/t1-parts-m, code at 041dc6fa9d (tests: test-5.log; product run at 0bf579c036: product-1.log, 4658 of 4659 passed, the failure governance.interface_index is "studio keys import", not in this change). Build: slot-6, windows-msvc-ninja Release, targets
mg_core_tests and mg_studio_tests. Outcome: PART (implemented and tested; three open items below). The converge that counts is
the outside one the lead names, on the commit after the final merge of main.

## FR/SC table

Entry point of every row: studio window > Composer session dock > "Start from MGL plan" (src/gui/composer_session.cpp:1773
button, :1814 startFromPlan, start() :589, runAsync :736, :750 `c->run()`), then src/orchestration/coordinator.cpp :1000
attachTools, :1001 runRole, the role's askProvider (src/orchestration/specialists/specialist_util.cpp:160 and the other
specialists), src/orchestration/roles/role.cpp:442 askProvider, the tool path :475-525.

| Id | Code (file:line) | Test (ctest name, labels) | Planted fault, red log |
|----|------|------|------|
| FR-001 | role.cpp:485-487 (outputBudgetTokens = the loop's tokens, minToolCallTokens = the turn allowance) | core.role_tool_use (tier_gate) rows (a), (b); backlog.mg_4554.ac01 (tier_gate) | planted-4554-options-not-set: options-not-set.log (core), options-not-set-studio.log (ac01) |
| FR-002 | src/ai/provider/toolloop.cpp:127-140 (MG-1954 rule, cap to left) | core.role_tool_use (a) 40 left: no tools, maxTokens 40; (b) second request no tools, maxTokens 100; backlog.mg_4554.ac01 | as FR-001 |
| FR-003 | role.cpp:511-512 (tool.budget_exhausted shown as budget.tokens, fallback code budget) | core.role_tool_use "token budget refusal mid-loop" and "the loop's own code is shown as budget.tokens" | planted-4554-loop-code-shown: loop-code-shown.log |
| FR-004 | role.cpp:507, role.cpp:344 (provenance JSON tools_withheld), coordinator.cpp:565, :582, :605-606 (role outcome and run log) | core.role_tool_use (a), (b); backlog.mg_4554.ac01 (outcome, record JSON, log line) | planted-4554-no-record-note: no-record-note.log |
| FR-005 | toolloop.h:88-91 (withholdOnUnreportedUsage, default true), toolloop.cpp:131; role.cpp:487 sets it false | core.role_tool_use (c) and the ample-budget row; ai.toolloop_truncated_code (tier_gate) new row and the unchanged MG-1954 row | planted-4554-withhold-after-unreported, planted-4554-option-ignored, planted-4554-minimum-above-allowance |
| FR-006 | no resend: the loop sends each turn once | core.role_tool_use (a) one request, (b) two requests | planted-4554-resend-with-tools: resend-with-tools.log |
| FR-007 | minimum = req.maxTokens after the provider cap (role.cpp:486); schema kept (toolloop.cpp:129 copies the request) | core.role_tool_use (a) maxTokens, (d) outputSchema kept; FR-003 row | planted-4554-schema-dropped: schema-dropped.log |
| FR-008 | docs/guides/ai-composer.md, "Budgets" item | docs.mg_4554_budget_text (labels docs; MG_GATE_DOCS in tests/gate_scope.cmake) | planted-4554-page-unchanged: page-unchanged.log |
| SC-001 | as FR-002 | core.role_tool_use (a) | as FR-001 |
| SC-002 | as FR-005 | core.role_tool_use: all rows pass; see open item 1 | - |

Red logs: C:/GIT/MidiGenesis-tmp/spec-handover/4554-plants-run-2026-12-24/ (summary.txt lists each plant and its failed lines).

## User path (P7 template)

```
PATH      window: studio (offscreen) > Composer session > Start from MGL plan, mock remote with consent, tools on, 8 calls
INPUT     the first tool round of a role reports 7900 of the session's 8192 output tokens
SEES      the role's next request has no tools and a limit <= 292; the role's answer is used; the log says "tools withheld"
STORED    the role outcome (roleOutcomeToJson) has tools_withheld true; nothing truncated
KILL      not tested: close at the answer and reopen (open item 2)
NOT       an ample budget: tools on every turn (core.role_tool_use ample-budget row)
TEST      backlog.mg_4554.ac01 (tier_gate), runs the dock's start action itself
```

## Open items (boxes stay open)

1. SC-002 "all existing rows unchanged": the row "the guard refuses a turn ... once the loop's output tokens are spent" had a loop
   budget of 5 tokens before the first request, which is exactly the case this feature changes (now sent without tools). Its
   fixture was changed to a 400-token budget with a 400-token first round; its assertions (budget.tokens, 1 call) are unchanged.
2. T005: the window test does not close and reopen the session (the record on disk and no resend after reopening are not tested).
3. T002 (e): the role path sets no MG-1101 final turn, so "the final turn's maxTokens is the budget left" cannot happen there; the
   loop's own final-turn cap stays covered by ai.toolloop_truncated_code. T006 checks tools, limits, system text and schema per turn
   with an ample budget, not a byte comparison with the build before the change.
