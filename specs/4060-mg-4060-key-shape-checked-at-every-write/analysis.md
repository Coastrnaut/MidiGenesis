# Analysis: MG-4060 (2026-12-22, read before implementation)

| ID | Category | Severity | Location | Finding | Done |
|---|---|---|---|---|---|
| E1 | Coverage | MEDIUM | FR-009, tasks T007 | no task tested that a compatible server's token with a foreign prefix still works | added to T007 |
| F1 | Inconsistency | LOW | FR-008, research R5 | research adds `anthropic.com`, the requirement did not name it | FR-008 corrected |
| B1 | Ambiguity | LOW | T013 | "the test registers that name every test" named no file | file named |

| Requirement | Tasks | Test that will show it |
|---|---|---|
| FR-001 one check | T002, T003 | T006: all validators agree on 16 values and on the limits |
| FR-002 one write step | T004, T005 | T007 per route with a counting store; T006 source check |
| FR-003 commands and key file | T003 | T009, T007 (file bytes) |
| FR-004 nothing changed | T005 | T007, T008, T009 compare key, ledger and file |
| FR-005 reason without value | T002 | T006 to T009 with the helper of T001 |
| FR-006 read for a request | T004, T010 | T011 |
| FR-007 named as not usable | T010 | T011 |
| FR-008 addresses | T012 | T006, connect check |
| FR-009 tokens | T004 | T007 |
| FR-010 old codes stay | T002, T003 | T006, and the existing credential tests unchanged |
| SC-001 to SC-003 | T006 to T011 | as above |
| SC-004 planted fault | T007, T014 | in-test plant and five by-hand plants |
| SC-005 person's way | T008, T009 | field and button, command |

Requirements 10, criteria 5, tasks 15, covered 100 %, critical 0, constitution conflicts 0.
