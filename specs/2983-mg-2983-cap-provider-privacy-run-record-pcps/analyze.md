# Specification Analysis Report: MG-2983

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| C1 | Coverage | LOW | data-model `unknown_roles`; tasks T003/T005 | attempt roles outside the run order are in the data model but only outcome roles are named in T003 | Fold into T005: attempt roles outside the run order go to `unknown_roles` too |
| U1 | Underspecification | LOW | spec Edge Cases (role with no outcome) | no fixture named for a role with no outcome | Fold into T004: at least one role row with no outcome shows fallback false |
| U2 | Underspecification | LOW | SC-003 | 0 provider calls holds by construction (values only, no provider object) | Accepted |

**Coverage**: FR-001 T002,T004; FR-002 T002,T004; FR-003 T003,T004; FR-004 T005,T007; FR-005 T006,T007; FR-006 plan (no file
of MG-061/484/2826 touched); FR-007 T004,T007,T008; SC-001 T004; SC-002 T007; SC-003 T004,T007. Coverage 100%.

Constitution: Qt-free mg_core, offline, fallbacks announced, no substitution, no secrets, synthetic fixtures. No conflict.
Metrics: 7 FR, 3 SC, 10 tasks, ambiguity 0, duplication 0, critical 0. Next: implement (C1 and U1 folded).
