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

# Converge record 2: MG-2576

- Date: 2026-12-25
- Commit: cebc399231 (code as committed; read from HEAD)
- Reader: slot-4 agent (built T010-T013), speckit-converge
- Outcome: **1 gap (MEDIUM, partial)**, appended as T014

| Item | (a) caller from a product entry point | (b) registered gate test | Verdict |
|---|---|---|---|
| FR-001 reopen check, announcement, 0 requests, offer | installStudioAiConnection -> QTimer -> StudioAiConnection::askSavedModelOnReopen (question box savedModelRetiredQuestion) | backlog.r8_303.ac03_studio_reopen_holds_retired_model (reopenAnnounces) | met |
| FR-002 old route | savedModelCheck / savedModelHold over settings without providers/claude/keptModelList | ac03 (oldRoute) | met |
| FR-003 accept/decline, next step held | StudioAiConnection::route and ::build, ModelManager::providerGateReason (so claudeConfig, MainWindow and Provider Studio sends) through qt::savedModelHold -> nextStepModel; answerSavedModelCheck on Yes | ac03 (reopenAnnounces: route, songConnection, peek, Models gate; Yes uses claude-opus-new) | met |
| Kept list written at connect | ClaudeConnector::commit -> ClaudeConnectCommitPort::keepModelList -> StudioConnectCommitPort::applyProfile | ac03 (keptAtConnect) | met |
| FR-004 one flow, both entries | StudioShell::connectAi(entry) from File > Connect AI and the settings AI section button aiConnectAi; StudioConnectionFlow plans with connectFlowSteps | backlog.r8_303.ac04_studio_connect_entries | partial: the window shows the local offer before the consent statement (T014) |
| FR-005 loopback-only offer | StudioConnectionFlow::onDetected shows the offer only when the plan has localOffer | ac04 (remote host: no offer dialog) | met |
| FR-006 / SC-004 plants | core plants in mg2576_connect_reopen_check; studio plants p1-p5 in C:/GIT/MidiGenesis-tmp/spec-handover/mg-2576/ | ac01..ac04 | met |

Person-visible text (owner wording): there is no new sentence. The reopen question and the held-step reason use the existing
announcement texts of connect_reopen.cpp, and the held reason adds the code "(connect.saved_model_retired)". The settings
AI section's new button reuses the File menu item's text "Conn&ect AI..." and its status tip. The question box title "Connect AI"
reuses the menu item's words. T014 needs a new consent sentence, which is owner wording.

# Converge record 3: MG-2576

- Date: 2026-12-25 (after the usage pause)
- Commit: 4b3542bc9b
- Outcome: **no new gap**; the one open item is still T014 (FR-004/US2-AC1/SC-003, partial, MEDIUM). tasks.md is unchanged.
- Checked again at HEAD: qt::savedModelHold in StudioAiConnection::route/build and ModelManager::providerGateReason (every
  Claude send through claudeConfig), the reopen question from installStudioAiConnection, ClaudeConnector::commit ->
  keepModelList, StudioConnectionFlow planned by connectFlowSteps for both entries, and the settings AI section button aiConnectAi.
- Evidence: backlog.r8_303.ac01..ac04 green in the targeted run (292 of 292,
  C:/GIT/MidiGenesis-tmp/spec-handover/mg-2576/logs/final-ctest.log). Studio plants p1-p5 are each red alone and green after
  (logs/p*-red.log, logs/green-after-plants.log).
- T014 stays open. It needs a new consent sentence shown before the local offer (owner wording), and that extra dialog
  changes the walked order of the existing connect-flow tests (r6_connect_flow, test_local_offer_asks_first), so it is left
  for the owner's wording instead of being written here.


## Lead decision 2026-12-25 (reversible)

The settings AI section button `aiConnectAi` was taken out: its text "nothing is sent until you agree" is not true while the
connect flow looks for a local model server before any statement is shown. FR-004 and SC-003 are therefore met for File >
Connect AI only; T014 (owner question) and T015 (the button) are open. MG-2576 is not converged until both are done.

## 2026-12-31 (feat/low-hanging-4, written, not built)

The button is back (T015): the flow asks before it looks (T014), so its text is true for what the button does. One thing stays as
it was: when the AI settings page is first shown it looks for LM Studio on this computer by itself (MG-589, `detectOnOpen`), before
the question of this flow. FR-007 names File > Connect AI, so it is not changed here.
