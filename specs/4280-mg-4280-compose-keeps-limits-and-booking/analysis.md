# Analysis: MG-4280 (2026-12-23, before the code)

| ID | Severity | Finding | Done |
|---|---|---|---|
| E1 | MEDIUM | T003 named no test for a cost limit without a price, a repair request stopped by a limit, and two jobs at once | added to T003 |
| F1 | LOW | FR-007 could be read as forbidding the one repair request | FR-007 says it is a new, checked request |
| E2 | LOW | FR-008 is checked by the number of requests, not by their text | accepted: the text is built by code this change does not touch |

Coverage: FR-001, 003, 008 → T003, T006; FR-002 → T003, T004 to T006; FR-004, 005 → T008, T009; FR-006 → T003, T007, T008;
FR-007 → T003, T008; FR-009 → T003, T008, T010. SC-001, 002, 004, 005 → T003; SC-003 → T008. No conflict with the
constitution, no task without a requirement.
