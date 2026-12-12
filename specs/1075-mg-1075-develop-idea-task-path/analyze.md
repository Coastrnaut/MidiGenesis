# Specification Analysis Report: MG-1075

Run 2026-12-10 over spec.md, plan.md, tasks.md, contracts/develop-idea.md and the constitution.

| ID | Category | Severity | Location(s) | Summary | Recommendation / disposition |
|----|----------|----------|-------------|---------|------------------------------|
| C1 | Coverage | MEDIUM | spec Edge Cases (several tracks); tasks T002 | Multi-track import scope listing had no test | Remediated: T002 adds a two-track case (one locked, one not protected) |
| C2 | Coverage | MEDIUM | spec Edge Cases (hook not locked); tasks T004 | The unprotected warning and the Lock hook offer were not exercised in the window | Remediated: T004 requests bass and drums before locking and checks the warning and control |
| I1 | Inconsistency | LOW | spec Functional Requirements | FR-010 is listed before FR-008 | Accept: ids are stable; order is cosmetic |
| A1 | Ambiguity | LOW | research R5 | Out-of-date is a panel state, not a ProposalSet state | Accept: data-model and contract name the panel state; MG-1060's set is unchanged |

**Coverage Summary**

| Requirement | Has task? | Tasks |
|-------------|-----------|-------|
| FR-001 | yes | T004, T006 |
| FR-002 | yes | T004, T006 |
| FR-003 | yes | T007, T008 |
| FR-004 | yes | T002, T003, T007 |
| FR-005 | yes | T002, T004, T007 |
| FR-006 | yes | T009, T010 |
| FR-007 | yes | T011, T012 |
| FR-008 | yes | T004 |
| FR-009 | yes | T013 |
| FR-010 | yes | T014 |
| SC-001 | yes | T004, T009 |
| SC-002 | yes | T011 |
| SC-003 | yes | T004 |
| SC-004 | yes | T013 |

**Constitution alignment**: no issues (Qt-free helper, offline, independent MIDI reading, one writer, honest log).

**Unmapped tasks**: T001 (setup), T015 (evidence).

**Metrics**: 10 FR + 4 SC; 15 tasks; coverage 100%; ambiguity 1; duplication 0; critical 0; high 0.

**Next actions**: implement after MG-1074 converges in this branch.
