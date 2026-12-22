# Specification Analysis Report: MG-1962

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| U1 | Underspecification | LOW | tasks.md T006 | The regex names test families (`mgl.lint`, `core.mgl_lint`, `r6.mgl.fixits`) that are guesses, not looked-up names. | At implement time, list the tests registered for lint and fixit goldens (`ctest -N`) and run those; record them in evidence/run.md. |
| A1 | Ambiguity | LOW | spec.md Clarifications Q2 | "test-only switch-free rerun" is awkward wording for the planted fault. | Read it as: the same notes without the theme PICKUP item must be warned; no code switch is added. |

**Coverage Summary Table:**

| Requirement Key | Has Task? | Task IDs | Notes |
|-----------------|-----------|----------|-------|
| FR-001 | yes | T002, T003 | |
| FR-002 | yes | T003 | total-whole case |
| FR-003 | yes | T004, T005 | |
| FR-004 | yes | T004, T005, T006 | old message pinned and goldens rerun |
| FR-005 | yes | T002 | |
| FR-006 | yes | T006 | no grammar/compiler change in any task |
| FR-007 | yes | T001, T005 | |
| SC-001..SC-004 | yes | T002, T005, T006 | |

**Constitution Alignment Issues:** none (Qt-free lint, deterministic, no provider, no quality claim).

**Unmapped Tasks:** T007 (evidence record; cross-cutting).

**Metrics:** requirements 7 FR + 4 SC; tasks 7; coverage 100%; ambiguity 1; duplication 0; critical 0.

## Next Actions

No critical issues: proceed to `/speckit-implement`; apply U1 while running T006.
