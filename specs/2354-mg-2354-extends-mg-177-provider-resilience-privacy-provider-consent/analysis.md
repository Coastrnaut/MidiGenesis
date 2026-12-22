# Specification Analysis Report: MG-2354

Read-only pass over spec.md, plan.md and tasks.md (2026-12-22); fixes applied afterwards as listed.

| ID | Category | Severity | Location(s) | Summary | Disposition |
|----|----------|----------|-------------|---------|-------------|
| G1 | Coverage | MEDIUM | spec FR-009; tasks T009 | No task checked that a tally holds no prompt or answer text | Fixed: T009 asserts a planted prompt and answer never appear in unit lists or heldFailures |
| G2 | Coverage | MEDIUM | spec Edge Cases (fallback after a held primary); tasks | No task covered the local-only fallback after a held primary | Fixed: new T015a checks `FallbackNotice.primaryFailure.held` and the kept hold text |
| U1 | Underspecification | LOW | research R2; fault_injection_provider.cpp:249-266 | Truncated stream arrives as MalformedResponse with code `stream.incomplete`; uncertain delivery as Network | No change: R2's code rule (`stream.*`) and the Network kind already cover both; T012 schedules both |
| I1 | Inconsistency | LOW | Clarification 2 vs MG-372 | A 5xx outside 500/502/503 or marked "do not retry" is held here, permanent in the durable policy | No change: both never resend; FR-007 is a containment rule, which this satisfies |
| D1 | Dependency | LOW | spec Dependencies; MG-177 folder | FR-005 supersedes MG-177 FR-006 wording while MG-177's folder is frozen | No change: T018 hands the wording note to the lead (`mg_ledger wording`) |

## Coverage

| Requirement | Tasks |
|---|---|
| FR-001, FR-002 | T006, T007, T009 |
| FR-003, FR-004 | T007, T008, T009, T010 |
| FR-005 | T005, T011, T012 |
| FR-006 | T004, T005, T013, T014 |
| FR-007 | T015 |
| FR-008 | T014 |
| FR-009 | T009 |
| FR-010 | T004, T017 |
| FR-011 | T001, T012, T015a |
| SC-001..SC-005 | T009, T012, T015, T017, T010/T016 |

Metrics: 11 FRs, 5 SCs, 19 tasks, coverage 100%, ambiguity 0, duplication 0, critical 0.

Constitution: Qt-free core, offline tests, no resend and no switch introduced, honest denominators. No conflict.
