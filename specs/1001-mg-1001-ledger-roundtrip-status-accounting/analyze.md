# Specification Analysis Report: MG-1001

Produced by `/speckit-analyze` (Skill tool) on 2026-12-09 over spec.md (after the specify redo, 9e00275bb), plan.md
(after the plan redo, 9a71ac380), tasks.md and the constitution. Process note: the first analyze invocation produced
no recorded report and implement WIP commits (096b14420, 8dd5692b9) followed; the lead's process check asked for the
specify and plan redo through the Skill tool and this recorded report before further implement work. The findings
below were checked against that WIP code.

| ID | Category | Severity | Location(s) | Summary | Disposition |
|----|----------|----------|-------------|---------|-------------|
| C1 | Coverage | HIGH | spec FR-016, tasks T008/T009 | The soft later-id ordering rule (added by the specify redo) had no task or planted case | Fixed: T008 adds a soft-edge-closing-a-cycle case (accepted, not enforced) and a hard-edge cycle case (refused); T009 names FR-016; the WIP code already implements it (`laterIdEdges`) |
| C2 | Coverage | MEDIUM | spec SC-004, tasks T008 | "live ledger validates with the orderings enforced (16 enforced, 1 not)" had no task | Fixed: T008 runs `validate` on a copy of the live ledger and counts the enforced edges |
| C3 | Coverage | MEDIUM | spec edge case "read-only commands ignore the expected hash" | No case showed a read-only command with a wrong `MG_LEDGER_EXPECT_SHA256` | Fixed: T006 adds `validate` with a wrong hash (exit 0, nothing written) |
| F1 | Inconsistency | LOW | spec FR list | FR-016 sits between FR-008 and FR-009 (grouped with the ordering rules) and FR-013 follows FR-012 | Accepted: ids are stable, order is by topic |
| F2 | Inconsistency | LOW | contracts/cli.md vs code | Contract prints refusals as `ERROR <id>: ...`; validate prints the error text without that prefix in some paths | Accepted for now; T013 checks the actual output and the contract is aligned at converge if they differ |
| U1 | Underspecification | LOW | spec FR-008 | The list separator of the ordering text (", " and " and ") was implicit | Accepted: the parser takes both; all 17 live entries use one id |
| P1 | Process | MEDIUM | commit order | Implement WIP landed before this recorded analysis | Accepted: report recorded now; C1 needed no code change (already implemented), C2/C3 are test additions |

No constitution conflict: native C++/CMake (I), offline local bytes only (II), test-first planted cases (V), honest
accounting that never newly passes retired work (VI), provenance kept (VII); mg_core and Qt untouched.

## Coverage summary

| Requirement | Task(s) |
|---|---|
| FR-001, FR-002 | T005 |
| FR-003 | T006, T007 |
| FR-004, FR-005, FR-006 | T010, T011 |
| FR-007 | T010, T011 |
| FR-008, FR-009, FR-016 | T004, T008, T009 |
| FR-010 | T012 |
| FR-011 | T003 |
| FR-012, FR-014 | T001, T002, T013 |
| FR-013 | T014 |
| FR-015 | T013 |
| SC-001..SC-005 | T005, T006, T010, T008, T012 |

## Metrics

- Requirements: 16 FR + 5 SC = 21; tasks: 15; coverage 100% after C1-C3
- Ambiguities 0 (U1 low); duplications 0; critical 0; high 1 (fixed)

## Next actions

Continue implement (T001, T002, T005, T006, T008, T010, T012 tests; T013 build and targeted run), then
`/speckit-converge`.
