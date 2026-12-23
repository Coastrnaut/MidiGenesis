# Analysis: MG-1621

| ID | Category | Severity | Location | Summary | Fix |
|---|---|---|---|---|---|
| A1 | Ambiguity | MEDIUM | spec SC-003 vs tasks T003 | SC-003 said "200 findings" while T003 plants 200 notes (one finding per moving pair, so about 199, and the exact count depends on MG-745's detector) | SC-003 says "at least 100 findings (more keys than fit)"; T003 asserts that count first |

Coverage: FR-001 T003 (1, stage-only report); FR-002 T003 (1, refusal, version count); FR-003 T003 (1, scope); FR-004 T002, T003 (2); FR-005
T002 (byte-identical when everything fits) and the area regex (MG-745 check unchanged). SC-001..SC-004 T003, T005.
Metrics: 5 requirements, 4 success criteria, 6 tasks, coverage 100%, 0 critical, 0 high, 1 medium (fixed).
Constitution: one merge action and one service; refusal stores nothing; old records unchanged; Qt-free; offline; no provider, spend or metric
rows; no GUI. Song kinds: workspace songs only.
Already on main: MG-745 (src/workspace/selective_merge.cpp:964-983; test core.r6_semantic_merge_scripted_approval,
tests/workspace/semantic_merge/semantic_merge_approval_check.cpp). New scope is the ledger test and the whole-key record cut.
