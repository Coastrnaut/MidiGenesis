# Specification Analysis Report: MG-1334

Run 2026-12-22 over spec.md, plan.md, tasks.md, data-model.md, contracts/spend-stream.md, quickstart.md and the
constitution (3.1.0). Findings were fixed in the same commit as this report.

| ID | Category | Severity | Location(s) | Summary | Fix applied |
|----|----------|----------|-------------|---------|-------------|
| I1 | Inconsistency | MEDIUM | plan.md Technical Context, Source Code; quickstart.md step 2 | Plan said six new preflight cases including `stream_busy` and an edit to kept-checks.tsv; tasks put `stream_busy` in spend_stream.cmake and kept-checks.tsv maps kept governance checks only | Plan and quickstart now say five preflight cases; kept-checks.tsv unchanged |
| U1 | Underspecification | HIGH | tasks.md (busy case) | The `busy` test had no deterministic second holder (two concurrent runs race) | Added `stream hold --streams DIR --lane L -- <command>` (tasks, contract, spec FR-005, plan summary); the test runs the inner `run` under it |
| I2 | Inconsistency | LOW | tasks.md | Task id `T014b` broke the sequence | Tasks renumbered T001..T020, references updated |

**Coverage Summary**

| Requirement | Tasks | Notes |
|---|---|---|
| FR-001 create | T005, T006, T008 | |
| FR-002 creation refusals | T005, T008 | codes match the contract |
| FR-003 four distinct parts | T006, T008 (`create_two`) | SC-001 |
| FR-004 show | T007, T008 (`show`) | |
| FR-005 lock check, hold | T014, T015, T018 | SC-004 |
| FR-006 preflight refusals | T010, T012, T013 | SC-002, SC-003 |
| FR-007 run lock | T016, T017, T018 | |
| FR-008 old route | T011, T012 (`stream_unregistered`) | SC-005 with the unchanged existing cases |
| FR-009 no send, no key, no spend | T012, T018 assert zero stand-in sends; T020 | no live run anywhere |
| FR-010 planted tests only | T008, T012, T013, T018 | stand-in CLI, planted folders |
| FR-011 run-all entries | T016, T017, T018 (`not_held`) | |

**Constitution alignment**: no conflict. Qt-free tools and core (I/II); no provider contact, reservation before send,
no resend and no silent key or provider switch untouched (III); one planted script plus preflight cases (V); stand-in
results never counted as model results, the old route announced (VI); key labels only (VII).

**Unmapped tasks**: none (T001-T004 setup and readers serve every story; T019-T020 polish).

**Pre-existing, not changed**: the interface index lists no mg_evidence command; T019 checks whether the two new schema
literals need rows.

**Metrics**: 11 FRs, 5 SCs, 20 tasks, coverage 100%, ambiguities 0 after fixes, duplications 0, critical 0.

**Next actions**: ready for implement by a build agent (not run here).
