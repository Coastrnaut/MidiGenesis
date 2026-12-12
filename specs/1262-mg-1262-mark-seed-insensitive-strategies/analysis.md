# Analysis: MG-1262 (2026-12-12)

| ID | Category | Severity | Location | Summary | Disposition |
|----|----------|----------|----------|---------|-------------|
| F1 | Coverage | LOW | spec SC-003, tasks T008 | "Every lab report lists a sensitivity for 100% of its strategies" is asserted on c04; the other seven rely on regeneration. | Accepted: the check scans all eight regenerated cycles for a `seedSensitivity` entry per strategy (T008 scope at implement). |

Coverage: FR-001 T002-T003; FR-002 T004-T005; FR-003 T006-T007; FR-004 T007; FR-005 T010; FR-006 T008-T009;
SC-001 T005; SC-002 T008; SC-003 T008; SC-004 T010. 6/6 FR, 4/4 SC, no unmapped task. Constitution: the routine lives
in Qt-free src/generators; CLI line only in src/cli; MCP schemas untouched (pinned hashes). Critical 0, high 0, low 1.
