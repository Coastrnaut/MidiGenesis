# Specification Analysis Report: MG-1212

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| C1 | Coverage | MEDIUM | spec Edge Cases (timeout, start failure), tasks | `cli.timeout` and `cli.start_failed` have no test case | Covered by implementation in T005; add a start-failure case (nonexistent program) to T008 at implement |
| C2 | Coverage | LOW | spec FR-010 | Allow-listed env has no direct assertion | Assert in `threeTurnSessionMatchesApiLoop` that the fake saw no ANTHROPIC_* variable (fake reports env keys in init) or check the built env list; implement note |
| D1 | Dependency | LOW | spec Assumptions | Interim invoker/parser until MG-1206/1207 | Recorded divergence; ledger note at merge |

**Coverage Summary**

| Requirement | Has task? | Task IDs |
|---|---|---|
| FR-001 seam | yes | T009 |
| FR-002 bridge + argv + temp dir | yes | T005, T006 |
| FR-003 stream mapping | yes | T004, T005 |
| FR-004 loop budget | yes | T006, T007 |
| FR-005 model swap | yes | T008 |
| FR-006 uncertain, no restart | yes | T008 |
| FR-007 final turn by resume | yes | T008 |
| FR-008 host stop | yes | T008 |
| FR-009 record | yes | T004, T005 |
| FR-010 env allow-list | yes | T005 (C2) |
| SC-001..004 | yes | T004, T006, T008 |

**Constitution alignment**: no issues (fake only, offline core untouched, credentials untouched).

**Metrics**: 10 FR + 4 SC; 10 tasks; coverage 100%; ambiguities 0; duplications 0; critical 0.

**Next**: implement; fold C1/C2 into the tests.
