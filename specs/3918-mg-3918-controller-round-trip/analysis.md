# Analysis: Controller curves survive the MIDI file (MG-3918), 2026-12-22

| ID | Category | Severity | Location | Summary | Recommendation |
|----|----------|----------|----------|---------|----------------|
| I1 | Inconsistency | LOW | plan.md Design notes, tasks T002 | The plan says "initial program and volume"; FR-001 says "program, volume and pan". | During implementation, name the exact events the export adds. The test lists them, so the stricter list governs. |
| U1 | Underspecification | LOW | tasks T005 | "fix the writer or reader" leaves open which one. | Decided by the failing case. Record the outcome in the notes, as T005 says. |

**Coverage**: FR-001 T002, FR-002 T002, FR-003 T003, FR-004 T003, FR-005 T002 and T003 (planted faults), FR-006 T005; SC-001 T002,
SC-002 and SC-003 T003, SC-004 T002 and T003. 6/6 FR and 4/4 SC covered (100%).
**Constitution**: mg_core only; real bytes, no mocks; planted faults. No issue.
**Metrics**: 6 requirements, 4 success criteria, 5 tasks, 0 ambiguities, 0 duplications, 0 critical.
**Next**: implement.
