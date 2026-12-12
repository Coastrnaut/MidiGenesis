# Analysis report: MG-1142 (speckit-analyze, read-only pass recorded)

| ID | Category | Severity | Location | Summary | Recommendation |
|----|----------|----------|----------|---------|----------------|
| U1 | Underspecification | LOW | tasks.md T010 | New test may need an audit row and tier assignment; governance checks decide | Follow the governance checks' own write/bless paths |
| C1 | Coverage | LOW | spec FR-007 (c) | D5 sub-check depends on the machine's evidence state | Already branch-printed (Clarifications); acceptable |

Coverage: FR-001 T004/T007; FR-002 T005/T007; FR-003 T005/T007; FR-004 T005/T007; FR-005 T002/T008; FR-006 T003/T006/T008; FR-007 T008/T009; FR-008 T007. SC-001 T008(c); SC-002 T007; SC-003 T008(b).
Constitution: no conflict (portable CMake, C++ tooling, test honesty).
Metrics: 8 FR, 3 SC, 10 tasks, coverage 100%, ambiguities 0, duplications 0, critical 0. Next: implement.
