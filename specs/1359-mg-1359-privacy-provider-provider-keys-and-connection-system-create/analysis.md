# Analysis: MG-1359 (speckit-analyze, 2026-12-22)

| ID | Category | Severity | Location | Summary | Resolution |
|----|----------|----------|----------|---------|------------|
| C1 | Coverage | MEDIUM | spec US1 scenarios 2-3; tasks | the new slot covers scenarios 1 and 4 and FR-003..005, not scenarios 2-3 | plan "Already on main" now names claudeJourney, nothingContactedBeforeAcceptance and gui.r6_connect_local_not_ready_explained, all in the regex |
| U1 | Measurability | LOW | SC-002, T009 | plants are tried by hand, not kept as tests | accepted: the plants touch product code; the report names each plant and its failing assertion |

Coverage: FR-001 T004; FR-002 T005 (+claudeJourney); FR-003 T003; FR-004 T006; FR-005 T007; FR-006 T001/T005 (stand-ins).
SC-001 T005; SC-002 T009; SC-003 T007.

Constitution: no conflict (offline default, consent before contact, no silent switch, mocks never count, no core change).
Requirements 6, tasks 10, coverage 100%, open ambiguities 0, duplications 0, critical 0.
