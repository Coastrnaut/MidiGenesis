# Specification Analysis Report: MG-3588

Read-only pass over spec.md, plan.md, tasks.md and the constitution (2026-12-14). Fixes applied after the pass are noted.

| ID | Category | Severity | Location(s) | Summary | Resolution |
|----|----------|----------|-------------|---------|------------|
| C1 | Coverage | MEDIUM | spec FR-010; tasks | Single-turn/no-tools refusal had no task (it is existing MG-1208 behaviour) | T017 now asserts cli.unsupported_request with 0 starts |
| I1 | Inconsistency | MEDIUM | spec FR-006 vs FR-009 | Auth mode logged "for every attempt" but records exist only for started attempts | T015 now states: refusals before start write one log line (code, auth mode, names only), no call record |
| A1 | Ambiguity | LOW | plan Performance Goals | "preview opens in under 1 s" has no task | Accepted: checked by hand in quickstart; not a gate criterion |
| U1 | Underspecification | LOW | spec Edge Cases | Provider switch while a preview is open is covered by FR-011 but has no dedicated test | Accepted: T013 cancel path covers the write side; switch test can be added in converge |

**Coverage summary**

| Requirement | Has task? | Task IDs |
|---|---|---|
| FR-001 | yes | T005, T006, T007 |
| FR-002 | yes | T008 |
| FR-003 | yes | T009 |
| FR-004 | yes | T011, T013 |
| FR-005 | yes | T002, T003, T004, T011 |
| FR-006 | yes | T015, T017 |
| FR-007 | yes | T017 |
| FR-008 | yes | T014, T017 |
| FR-009 | yes | T015, T017 |
| FR-010 | yes | T017 |
| FR-011 | yes | T017 |
| FR-012 | yes | T003, T012, T013 |
| FR-013 | yes | T007, T019 |
| FR-014 | yes | T011 |
| FR-015 | yes | T009 |
| FR-016 | yes | T015, T016 |
| FR-017 | yes | T003, T004 |
| FR-018 | yes | T002, T003, T004, T012, T013 |
| SC-001..SC-005 | yes | T004, T013, T017, T019 |

**Constitution alignment**: no issues (Qt-free guard in mg_core; offline default; consent; privacy of logs).

**Unmapped tasks**: none (T001, T018, T019 are setup/polish).

**Metrics**: 17 FR, 5 SC, 19 tasks, coverage 100%, ambiguities 1 (LOW), duplications 0, critical 0, high 0.

**Next action**: ready for /speckit-implement after the pinned gate is green.

## Re-run 2026-12-14 after Codex ruling 9ede3ea1b

Edits applied: the 24 is now a proof-run budget (FR-018: durable, append-only, D 4, B 6, E 4, C 10, written before the
start, never reset; captured cases cost zero), normal studio use has no default cap (FR-012: percentage limits plus an
optional personal cap), readings show source and age, are invalid after any send start and are checked again at launch
(FR-004, FR-005, US2-4), and the 95% default is marked pending owner confirmation. The earlier conflict between
spec.md lines 137, 156-159 and 178 (a product default of 24) is gone; contract, data model, research R2/R6, plan and
tasks T002, T003, T004, T011, T012, T013 follow.

| ID | Category | Severity | Location(s) | Summary | Resolution |
|----|----------|----------|-------------|---------|------------|
| R1 | Consistency | MEDIUM | FR-018, data-model CliCallRecord | "Fake-program sends never write to the budget" needs a test-visible signal | Accepted: the existing `mock` field of the call record marks fake starts; T013 asserts no row for a captured case |
| R2 | Underspecification | LOW | FR-018 | Exact per-user data folder is platform-specific | Accepted: the studio's existing per-user data location; named at implement time |
| R3 | Pending decision | LOW | FR-005 | 95% five-hour default pending owner confirmation | Recorded; only the default value can change |

Metrics after the re-run: 18 FR, 5 SC, 19 tasks, coverage 100%, critical 0, high 0.

## Re-run 2026-12-14 after owner decision 91

Owner decision 91 (relayed by the PM: "yes approve all as recommended") confirms the 95% five-hour pause as the
default, configurable or set lower, with the 79% weekly stop. The "pending owner confirmation" marks in the
clarifications, US2-2, FR-005 and the data model were replaced with the decision. Finding R3 is closed. No new
findings: critical 0, high 0; coverage unchanged (18 FR, 19 tasks, 100%).
