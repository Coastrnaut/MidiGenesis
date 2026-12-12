# Specification Analysis Report: MG-1037

Run: /speckit-analyze on spec.md, plan.md, tasks.md (plus data-model.md, contracts/oracle-smf-cli.md) and the
constitution, 2026-12-09. Read-only pass; dispositions below were applied afterwards in the "MG-1037 analyze" commit.

| ID | Category | Severity | Location(s) | Summary | Disposition |
|----|----------|----------|-------------|---------|-------------|
| I1 | Inconsistency | MEDIUM | data-model.md "Contract case"; contracts `--region`; tasks T020; spec US3 T7 | T7 (region membership) is not visible in `--tuples` output, yet the case table allows only modes check/tuples/dump. | Fixed: mode `region` added to the case table (data-model) and to T008; T7 expectation is the `--region` output for the four onsets. |
| U1 | Underspecification | MEDIUM | spec FR-010 vs research R5, data-model flags | Tempo/meter tick scaling and its `ppq_not_integral` flag appear in research and the data model but not in the spec. | Fixed: FR-010 extended to tempo and meter ticks (flag on the conductor track index, map entry dropped). |
| C1 | Coverage | LOW | spec US3 T2; tasks T008 | T2's byte identity with T1 is only implied by two expected files. | Fixed: T008 states T1 and T2 use the same expected file `expected/t1_t2.tuples.txt`, so identity is checked by the driver. |
| A1 | Ambiguity | LOW | spec FR-006 vs contracts `--check` | The spec's ok line names format, division and track count; the contract adds chunk lengths. | Accepted: contract is a superset; AC01 needs chunk lengths; spec FR-006 wording updated to name chunk lengths. |
| A2 | Ambiguity | LOW | plan "whole contract run under 30 s" | A timing goal in a quiet-window period; no timing measurement is allowed. | Accepted: goal only, not measured; the CTest TIMEOUT 300 is the bound. |

**Coverage Summary**

| Requirement | Has task? | Task IDs |
|---|---|---|
| FR-001 hand-typed hex, mids via oracle | yes | T002-T007, T014, T015 |
| FR-002 manifest and hex=mid check | yes | T015, T017 |
| FR-003 S6 cases verbatim, G17 reuse | yes | T006, T008, T015 |
| FR-004 refusal fields | yes | T011, T012 |
| FR-005 pinned texts unchanged | yes | T011, T023 |
| FR-006 `--check` | yes | T013 |
| FR-007 chunk refusal before allocation | yes | T002, T012 |
| FR-008 reporting pairing | yes | T016 |
| FR-009 vel 0, FIFO, EOT close | yes | T016 |
| FR-010 scaling and flag | yes | T019 |
| FR-011 no channel, program | yes | T019 |
| FR-012 track identity | yes | T007, T019 |
| FR-013 region helper | yes | T019, T020 |
| FR-014 canonical JSON | yes | T020 |
| FR-015 mutation run | yes | T021 |
| FR-016 hand expectations, planted values | yes | T008, T009, T017 |
| FR-017 CTest and governance kept | yes | T018, T023 |
| FR-018 offset rule | yes | T012, T008 |
| SC-001..SC-006 | yes | T017, T021, T023 |

**Constitution alignment**: no conflict (independence, offline, determinism, test-first, honest flags).
**Unmapped tasks**: none (T001, T010, T022, T024 are setup, commit, build and record steps).

**Metrics**: 18 FR + 6 SC; 24 tasks; coverage 100%; ambiguities 2 (low); duplications 0; critical 0; high 0.

**Next actions**: medium and low findings fixed or accepted; proceed to /speckit-implement once the lead allows
implementation (see the predecessor note in spec Assumptions).
