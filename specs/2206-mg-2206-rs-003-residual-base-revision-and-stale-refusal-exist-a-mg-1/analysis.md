# Specification Analysis Report: MG-2206

Read-only cross-check of spec.md, plan.md and tasks.md against the constitution (3.1.0). Recorded by the speckit-analyze step.

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| C1 | Coverage | LOW | spec.md Clarifications Q1, tasks.md T010 | The chord-only change giving `ai.bar_diff.no_change` is not named in a test task. | Add a chord-only case to the T010 refusals during implement. |
| I1 | Inconsistency | LOW | spec.md Clarifications Q3, contracts/bar-diff-request.md | Clarification says "`sendBarDiff`-style gate"; the contract names `sendBarDiff`. | Same thing; no change needed. |

**Coverage Summary**

| Requirement | Has task? | Task IDs | Notes |
|---|---|---|---|
| FR-001 changed bars, exactly one | yes | T003, T005, T010 | |
| FR-002 window content, clamped | yes | T005, T006, T008 | |
| FR-003 base revision and window named | yes | T005, T006 | |
| FR-004 MG-488 privacy rules | yes | T005, T006 | private Pad markers absent |
| FR-005 send-time stale refusal, no send | yes | T009, T010 | |
| FR-006 refusal codes | yes | T005, T010 | |
| FR-007 deterministic | yes | T006 | |
| FR-008 core, no network | yes | T001, T011 | Qt-free link guard in the gate |
| SC-001..SC-005 | yes | T006, T007, T008, T010 | |

**Constitution alignment**: no issue (Qt-free core, offline, privacy reuse, base revision and stale refusal).

**Unmapped tasks**: none (T002 and T011 are build and registration).

**Metrics**: 8 requirements, 5 success criteria, 11 tasks, coverage 100%, ambiguities 0, duplications 0, critical 0.

**Next actions**: proceed to implement; fold C1 into T010.
