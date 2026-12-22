# Specification Analysis Report: MG-2528

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| U1 | Underspecification | MEDIUM | spec.md FR-002, US1 AS2; tasks.md T006 | "declined before send" call-log entry is not mapped to a record shape; T006 checks only zero sends. | Define it as the `routing.profile_unavailable` record with next step `consent_declined`; assert it in T006. |
| E1 | Coverage | LOW | plan.md Performance Goals | "summary build under 1 ms" has no task and no requirement. | Remove from the plan (no requirement asks for it). |

**Coverage**: FR-001 T003/T006; FR-002 T004/T006 (after U1); FR-003 T003/T006; FR-004 T007/T008; FR-005 T007/T008; FR-006
T011/T012; FR-007 T009/T010; FR-008 T010; FR-009 T002; FR-010 all tests (mocks); FR-011 T006/T008/T010/T011 (P1-P5);
FR-012 T004. SC-001..005 covered by T006, T008, T010, T011.

**Constitution**: no issues. **Unmapped tasks**: none.

**Metrics**: 12 FR, 15 tasks, coverage 100%, ambiguity 0, duplication 0, critical 0.

**Resolution (applied after the report)**: U1 and E1 fixed.
