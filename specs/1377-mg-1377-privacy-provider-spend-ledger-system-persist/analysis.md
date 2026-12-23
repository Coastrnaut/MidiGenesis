# Specification Analysis Report: MG-1377

Run of `/speckit-analyze` on spec.md, plan.md, tasks.md (with research.md, data-model.md, contracts/carryover.md) and the
constitution 3.1.0. Every finding below was fixed in the same commit; the "Fix" column says where.

| ID | Category | Severity | Location(s) | Summary | Fix |
|----|----------|----------|-------------|---------|-----|
| U1 | Underspecification | HIGH | spec FR-008, contract "Storing", T006 | "Exactly one subsequent attempt" was guarded only against a refusal of the carried-over attempt itself; a later plain `send` of the same request, refused again for credit, could open a second carry-over on a third key | FR-008, contract and T006 now refuse a new carry-over whenever any carry-over (open or used) with the same request identity exists; data-model transition note aligned |
| I1 | Inconsistency | MEDIUM | spec FR-011, T006 | FR-011 asked for a journal-sink record, but the MG-871 journal sink takes rollover records only; a carry-over is not one | FR-011 and T006 now say: announced as a notice; the existing rollover record goes to the journal sink unchanged; the carry-over itself lives in the ledger |
| C1 | Coverage | MEDIUM | spec FR-012, T004 | The ring-view rows had a task but no test assertion | T009 asserts the `carryovers[]` view row (no request hash in it) |
| C2 | Coverage | MEDIUM | spec Edge Cases (last key, record bound) | No test for the last-key stop or `keyring.carryover_full` | T009 adds a last-key ring (stop, no carry-over) and a full list (10 000 planted records) |
| A1 | Ambiguity | LOW | contract "Storing" step 2 | "the request is not itself a carried-over attempt" was redundant (only `send` calls the overload) and unclear | replaced by the identity rule of U1 |

## Coverage summary

| Requirement | Has task? | Task IDs |
|---|---|---|
| FR-001 confirmed unprocessed | yes | T006, T007, T010 |
| FR-002 store with rollover, id in message | yes | T006, T007, T009 |
| FR-003 request identity | yes | T007, T009 |
| FR-004 explicit second attempt | yes | T005, T008 |
| FR-005 checks, reserve and mark before call | yes | T008, T009 |
| FR-006 one call, amendment 001 settlement | yes | T008, T011 |
| FR-007 no carry-over for uncertain / unconfirmed | yes | T007, T010 |
| FR-008 no further carry-over for the identity | yes | T006, T008, T009 |
| FR-009 integer micro-USD | yes | T002, T011 |
| FR-010 optional field, old route | yes | T003, T011 |
| FR-011 notices, no secrets | yes | T006, T009 |
| FR-012 ring view | yes | T004, T009 |
| FR-013 mock only | yes | T009-T012 |
| SC-001..SC-004 | yes | T009 (SC-001), T010 (SC-002), T011 (SC-003, SC-004) |

**Constitution alignment**: no conflict (Qt-free core, offline tests, no automatic resend, no silent key switch,
reservation before send, privacy by hash and labels only).

**Unmapped tasks**: none (T001, T013-T015 are process tasks).

**Metrics**: 13 functional requirements, 4 success criteria, 15 tasks, coverage 100%, ambiguities 1, duplications 0,
critical issues 0. After the fixes: 0 open findings.
