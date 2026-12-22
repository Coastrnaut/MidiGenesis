# Specification Analysis Report: MG-3079

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| C1 | Coverage | LOW | spec.md SC-003, tasks.md T009 | `release.offline_smoke` needs the studio and Qt; it is in T009's regex and may be slow | Keep; run it once in the targeted run |
| U1 | Underspecification | LOW | spec.md Edge Cases (UDP) | The live mode has no UDP-bound child; UDP is covered by the pure planted case (T008) only | Accept: the classification of UDP rows is already proved by the existing self-test fixtures |
| F1 | Inconsistency | LOW | plan.md vs tasks.md | Plan names the helper `isListener`; data-model calls it "Listener (derived)" | Same concept; no change |

## Coverage Summary

| Requirement | Has Task? | Task IDs |
|-------------|-----------|----------|
| FR-001 | yes | T002, T008 |
| FR-002 | yes | T002, T005 (client), T008 |
| FR-003 | yes | T002, T007 |
| FR-004 | yes | T003 |
| FR-005 | yes | T004, T005, T006 |
| FR-006 | yes | T008 |
| FR-007 | yes | T002 (key only when on), T009 (existing tests) |
| SC-001..003 | yes | T009, T010 |

Constitution alignment: no issues (tool code only, offline, loopback sockets, C++/CMake).
Unmapped tasks: T001, T011 (resumability housekeeping).

Metrics: 7 FR + 3 SC; 11 tasks; coverage 100%; ambiguity 0; duplication 0; critical 0.

Next actions: proceed to implement; only LOW findings.
