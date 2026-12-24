# Outside converge: MG-2576

- Date: 2026-12-24
- Commit: 8d6b3e0d23
- Batch: groups-1378-g1 (decision 446, dialogue A, A3; group-brief 5b)
- Reader: outside converge sub-reader (built none of this feature)
- Outcome: **gaps**

Product entry points searched: src/cli*, src/mcp, src/studio, src/gui (CLI commands, MCP tools, studio window actions).
The only callers of `checkSavedModelOnReopen`, `applyReopenAnswer`, `nextStepModel` and `connectFlowSteps`
(include/midigenesis/ai/connect_reopen.h:36,38,47,61; src/ai/provider/connect_reopen.cpp:27,48,53,69) are in
tests/core_standalone/mg2576_connect_reopen_check.cpp. No CLI, MCP or studio code includes connect_reopen.h. The plan
itself names the window wiring (File > Connect AI, settings AI section, reopen dialog, writing the kept model list) as a
slot 8 split that is not in this commit.

| Item | (a) caller from a product entry point | (b) registered gate test (labels, result in join-r1-product.log) | (c) user-visible promise text, checked? | Verdict |
|---|---|---|---|---|
| FR-001 reopen check, announcement, 0 requests, offer | not reached (test-only: mg2576_connect_reopen_check.cpp:73-75) | backlog.r8_303.ac01 (tier_gate, Passed) | "The saved Claude model <id> is retired. Nothing was sent. Use <id> instead?" (connect_reopen.cpp:36); checked by exact text, test :76, :107; never shown by any window | gap: not reached |
| FR-002 old route without kept list | not reached | backlog.r8_303.ac01 (tier_gate, Passed) | none | gap: not reached; no settings code keeps a model list, so in the product every reopen is the old route |
| FR-003 accept/decline, next step held `connect.saved_model_retired` | not reached; no AI step path calls nextStepModel | backlog.r8_303.ac01 (tier_gate, Passed) | hold reason `connect.saved_model_retired`, checked in test only | gap: not reached (money: a retired saved model is still used silently by the real AI step path) |
| FR-004 one flow, consent first, both entries | not reached; File > Connect AI and settings AI section do not call connectFlowSteps | backlog.r8_303.ac02 (tier_gate, Passed) | consent statement order checked in test only | gap: not reached (consent ordering in the real window not proven by this id) |
| FR-005 loopback-only local offer | not reached | backlog.r8_303.ac02 (tier_gate, Passed) | none | gap: not reached |
| FR-006 planted reverted decisions | test program itself (mg2576_connect_reopen_check.cpp planted modes) | backlog.r8_303.ac01, .ac02 (tier_gate, Passed) | n/a | met (in the decision functions only) |
| SC-001 0 requests by reopen check | not reached | backlog.r8_303.ac01 (Passed) | n/a | gap: not reached |
| SC-002 next step uses offered / none on retired | not reached | backlog.r8_303.ac01 (Passed) | n/a | gap: not reached |
| SC-003 identical step lists, consent first | not reached | backlog.r8_303.ac02 (Passed) | n/a | gap: not reached |
| SC-004 planted reverts rejected | test | backlog.r8_303.ac01/.ac02 (Passed) | n/a | met |

Gaps: 8 (FR-001..FR-005, SC-001..SC-003 not reached from any product entry point). First gap: decisions are test-only;
the slot 8 window split is absent.
