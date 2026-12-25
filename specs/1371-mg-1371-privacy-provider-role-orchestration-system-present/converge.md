# MG-1371 converge

Date: 2026-12-24. Code commit: 1933b85f96 (branch feat/group-22-ai-routes, merged with integ/rolling 635d5b5629).
Outcome: DONE for the counting and the off case; the user path waits for the owner (see below).

| Id | Entry point | Registered test |
|----|-------------|-----------------|
| FR-001..FR-003 | src/ai/provider/toolloop.cpp:258 (counts per follow-up turn: calls left, call limit, output tokens left from reported usage) | backlog.cap_0085.ac01_tell_model_remaining_budget_turn |
| FR-004 | toolloop.cpp:263 (newest results turn only; never the first request; not after the last allowed call) | same |
| FR-005 | the sentence is built by the caller's function; no product wording | same (test wording only) |
| FR-006 | ToolLoopOptions::budgetNotice empty by default: requests byte-identical | same (off case), core.final_turn |
| FR-007 | scripted provider only | same |
| SC-001 | 3 follow-ups: 3, 2, 1 calls left and the token counts | same |
| SC-002 | notice off: 0 requests differ | same |
| SC-003 | planted-1371-fixed-figure.patch (and planted-1371-notice-when-off.patch) | fixed-figure turned the check red (C:/GIT/MidiGenesis-tmp/spec-handover/group22-plants1-red.log); notice-when-off turned it red (C:/GIT/MidiGenesis-tmp/spec-handover/group22-plants2-red.log) |

Acceptance (seven fields):
```
PATH   none yet: the notice sentence is owner text (conflict 0081.2 with MG-1367 needs an owner ruling), so no role or command turns it on
INPUT  a 4-call scripted tool conversation with an output budget
SEES   (test wording) the follow-up turns' counts 3, 2, 1 and the tokens left
STORED nothing new
KILL   not applicable
NOT    notice off: every request byte-identical to a run without the feature
TEST   backlog.cap_0085.ac01_tell_model_remaining_budget_turn (gate tier), tool loop level (rule 4: user path unmet until the owner's wording)
```
Deviation: the contract named a fixed notice line and a bool; built as a caller-supplied function `budgetNotice(BudgetNoticeCounts)` so no product sentence ships. Waits for owner: the model-facing notice sentence and the 0081.2 ruling. T001 golden hash file not made (the off case is compared byte for byte in the test). Checklist boxes are left to the outside reader.
