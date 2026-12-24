# Outside converge: MG-1980

- Date: 2026-12-24
- Commit: fc642405e1 (read in the code copy at main f6810460c9; no src/ or tests/ change since)
- Batch: batch-01
- Outcome: gaps (1)

Entry chains: studio window, Brief panel "Plan" (src/gui/brief_panel.cpp:161 -> :262 `planSong`) and CLI `studio song`
plan (src/cli/studio/studio_song.cpp) -> planner in src/orchestration/llm_song_plan.cpp: first request :940, repair
request :993 `recordRequest(..., &rejected)` -> :878-919 (rejected turn: codes clipped with `codes_dropped`, `no_plan`,
text as a local-only Draft blob in the same transaction, :867 `rejectedTurnOf`) -> reader :1367-1405 (`rejectedTurns`,
availability present / not_in_copy / no_plan; final refused turn from the result event :1394-1405) -> CLI JSON
studio_song.cpp:344-357 `plan.rejected_turns` (codes, text hash, never text).
Tests: T = `ai.repair_turn_record` (tier_gate, Passed; tests/refused_plan.cmake:23), A = `test_refused_plan_archive`
(tier_gate, Passed; tests/workspace_qt/test_refused_plan_archive.cpp:155-181), C = `core.r6_studio_song_flow`
(tier_gate, Passed; tests/core/CMakeLists.txt:1674, case rejectedTurnCase song_flow_check.cpp:865/903),
P = `ai.repair_turn_payload` (tier_gate, Passed).

| Item | (a) caller from entry point | (b) gate test | (c) promise texts; checked? | Gap |
|---|---|---|---|---|
| FR-001 rejected turn stored before the repair request | llm_song_plan.cpp:993 -> :878-919 | T (repaired case :107-137) | — | no |
| FR-002 final refused turn in the same list | :1394-1405 | T (refused case :157-167) | — | no |
| FR-003 reader returns every turn in order with codes, text or availability | :1367-1405 | T (incl. reopened workspace :144) | availability "not_in_copy" / "no_plan" values; T checks | no |
| FR-004 local-only drafts, out of portable archive | :913-919 (kLocalOnlyDraftField) | A (no rejected text blob in archive, :175) | — | no |
| FR-005 old attempts read as today; prompts unchanged | reader tolerates missing `rejected` | T (old events case; digest unchanged :137); P | — | no |
| FR-006 CLI JSON lists turn, codes, hash | studio_song.cpp:344-357 | C rejectedTurnCase | catalogue description studio_song.cpp:1104; command-catalog regenerated | no |
| SC-001 repaired 1 turn, refused 2, exact codes and text | as above | T | — | no |
| SC-002 default archive holds no rejected text | as FR-004 | A | — | no |
| SC-003 no provider request; prompts byte-equal | scripted mocks in T, C | T, P | — | no |
| Plan: planted faults F1-F3 (research.md:14) run once and recorded | — | none on record | — | **yes** |

Gaps:
1. Planted faults F1-F3 (T011) not run on record. Existing open task T011 covers it; no Convergence phase appended.

Record note: every task box T001-T012 is `[ ]` although the work is in and its tests passed in gate 2.
