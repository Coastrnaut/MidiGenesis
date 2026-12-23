# Specification Analysis Report: MG-1353

| ID | Category | Severity | Location(s) | Summary | Recommendation / fix |
|----|----------|----------|-------------|---------|----------------|
| I1 | Inconsistency | HIGH | tasks.md T013; contracts/lane-cell.md resume/rerun; research R3 | AC-5's planted fault is "the stop step is skipped". The design made `lane_stop` (written only by `record`) the sole stop signal, so a driver that skipped recording the stop would resume freely; T013's planted case was muddled. | Fixed: resume and rerun also count the trailing zero-token streak themselves (`--streak-limit`, default 3) and refuse when it reaches the limit even without a `lane_stop` line; T013 plants exactly that log. |
| C1 | Coverage | HIGH | spec FR-008, SC-005; contract fence-check | AC-4's planted fault is "the fence step is skipped". fence-check only judged keys that had a fence, so an unfenced key-4 live in both the frozen and the P1 ledger passed. | Fixed: fence-check refuses `unfenced_shared_key` when a key label is live in two ledgers (one writer per key); FR-008, SC-005, contract, T014/T015 updated. |
| A1 | Ambiguity | MEDIUM | spec SC-003; tasks T011 | "differs in exactly 2 fields" while the rerun spec also adds `rerun_of_attempt`, `attempt_outcome_sha256` and sets `backend` api. | Fixed: SC-003 now says of the cell's own fields only `attempt` and `key_label` change; the added rerun fields are listed. |
| U1 | Underspecification | LOW | data-model "rate_limit → same key later" vs contract `retry_same_key` | Wording drift only. | Fixed: data-model uses `retry_same_key`. |

**Coverage summary**

| Requirement | Tasks |
|---|---|
| FR-001 | T006, T007 |
| FR-002 | T006, T007 |
| FR-003 | T006, T007 |
| FR-004 | T006 |
| FR-005 | T008, T009 |
| FR-006 | T010, T011 |
| FR-007 | T012, T013 |
| FR-008 | T014, T015 |
| FR-009 | T006, T014, T015 (ledger hashes unchanged) |
| FR-010 | T006, T007 (no message text in records) |
| FR-011 | T004, T005 |
| SC-001..SC-006 | T007, T009, T011, T013, T015, T016 |

**Constitution alignment**: no conflict (offline, no Qt or network in mg_evidence, mocks labelled, no automatic resend,
no silent key switch).

**Unmapped tasks**: T001, T017, T018 (setup and polish).

**Metrics**: 11 requirements, 6 success criteria, 18 tasks, coverage 100%, ambiguities 1 (fixed), duplications 0,
critical 0.

Next action: ready for implement by a build agent.
