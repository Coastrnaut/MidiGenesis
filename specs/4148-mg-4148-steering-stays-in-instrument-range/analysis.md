# Analysis: MG-4148 (2026-12-22)

Read: spec.md, plan.md, tasks.md, research.md, contracts/, constitution 3.1.0.

| ID | Category | Severity | Where | Finding | Done |
|---|---|---|---|---|---|
| E1 | Coverage | HIGH | AC-2 of the ledger, FR-006, FR-007 | both speak of the status line when nothing changes; a refused alternative beside one that changes had no requirement | FR-009 added, T007 extended |
| C1 | Underspecified | MEDIUM | edge case "notes outside", T006 | with notes far above the instrument the lowest and highest pitch for new notes can cross | T005 `edges` has this case; the rule keeps an octave of room |
| F1 | Inconsistency | LOW | spec, success criteria | SC-006 stood before SC-005 | order fixed |

Checked and fine: the variant job is the only other caller of a steered regeneration and uses the same function; a lead part with a program
outside the lead list has no entry of its own (`instrumentForTrack` compares role and program), so R4 holds.

## Coverage

| Requirement | Tasks |
|---|---|
| FR-001 | T003, T006 |
| FR-002 | T006 |
| FR-003 | T002 |
| FR-004 | T002 |
| FR-005 | T006, T011 |
| FR-006 | T007, T009 |
| FR-007 | T007, T009 |
| FR-008 | T003, T005 |
| FR-009 | T007 |
| SC-001, SC-002 | T003 |
| SC-003 | T002 |
| SC-004 | T011 |
| SC-005 | T008 |
| SC-006 | T002 |

Constitution: no conflict. Tasks without a requirement: T001 (registration), T010 (guide), T012 (planted faults). Requirements 9 and criteria 6,
tasks 12, coverage 15 of 15, open findings 0 (critical 0).
