# Analysis: MG-1340 (speckit-analyze, 2026-12-22)

| ID | Category | Severity | Location | Summary | Fix applied |
|----|----------|----------|----------|---------|-------------|
| I1 | Inconsistency | MEDIUM | data-model.md R6, tasks T003 | A registration with repairs != 0 was both malformed (exit 3, T003) and a refusal (R6, exit 7). | R6 now checks the dry run only; the registration's repairs is a malformed-input rule (T003). |
| C1 | Coverage | MEDIUM | spec SC-004, tasks T009/T010 | "Starts zero programs, zero network" had no check in the test. | T010 also fails when tools/evidence/arm_registration.cpp includes proc.h or a network header or calls `launch`/`std::system`. |
| A1 | Ambiguity | LOW | spec Edge Cases "Rounding" | "each cell is rounded up once" did not name the rounding. | data-model.md and T004 name the paid tool's `worstMicrosOf`; no spec change needed (wording kept). |
| S1 | Style | LOW | spec FR-009 placed before FR-006 | FR order. | Left as is (ids are stable; order does not change meaning). |

Coverage: FR-001 T003; FR-002 T005; FR-003 T005; FR-004 T007, T004; FR-005 T005; FR-006 T009; FR-007 T009, T010;
FR-008 T006, T008, T010; FR-009 T003, T009. SC-001..SC-003 T010; SC-004 T010 (after C1).
Metrics: 9 FR, 4 SC, 12 tasks, 100% FR coverage, 0 critical, 0 high, 2 medium (fixed), 2 low.
Constitution: no conflict (Qt-free, offline, no paid call, planted tests).
