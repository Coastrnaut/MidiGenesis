# Analyze report: MG-1016 (F31-B)

Run 2026-12-09 through /speckit-analyze on spec.md, plan.md and tasks.md (with research.md, data-model.md,
contracts/invariant-map.md and the constitution). No extension hooks are registered.

## Findings

| ID | Category | Severity | Location | Summary | Disposition |
|----|----------|----------|----------|---------|-------------|
| I1 | Inconsistency | MEDIUM | data-model.md vs spec FR-003/FR-012 | data-model.md says `harness` rows name `research.r6_*` tests, but no FR made that a check failure. | Fixed: FR-012 now requires it and says the map check fails otherwise; T010 names it. |
| I2 | Inconsistency | LOW | spec SC-002 vs FR-003/FR-012, T011 | SC-002 said "at least 7" planted failures; FR-003 plus FR-012 give 8 and T011 plants 8. | Fixed: SC-002 says at least 8. |
| A1 | Ambiguity | MEDIUM | spec US2 AS1 | "no unit is dropped from the record" had no measurable form. | Fixed: "24 units counted, none listed as excluded". T003 asserts it on the crash-seed case. If the recorded case lists an exclusion, the implement step records that and keeps the hand-written value from the case, not the code. |
| U1 | Underspecification | LOW | tasks T002 | Include order of `r7_entry_cases` against tests/evidence was unknown. | Resolved: it is defined through tests/governance/CMakeLists.txt (tests/CMakeLists.txt line 41) before tests/evidence (line 72). The guard stays. |
| U2 | Underspecification | LOW | spec US4 AS2 | "byte-identical record" does not name which output. | Accepted: the record is the analysis envelope's `/result/result` in canonical JSON form (the harness `mgh::canonical`). T007 uses that. |
| U3 | Underspecification | LOW | spec US3 AS2 | Where the E42 step record lives in a built run folder is not named. | Accepted as an implementation detail: T005 finds the step record that `entry analyze` reads (`steps.json`, the run's `docs[].paraphrases` list) at implement time. The refusal code and message are fixed by the clarification. |
| G1 | Coverage | LOW | E06/E29 AC02 | The native step-loop test covers E17 only; E06/E29 rely on harness assertions. | Accepted and honest: these are `harness` rows (spec US2 AS4, Assumptions); MG-1085 must port them before retirement. Reported as an open item. |

No CRITICAL or HIGH findings. No constitution conflicts: C++/CMake only, Qt-free, offline, dev inputs only, no
entry or registration change.

## Coverage

| Requirement | Tasks |
|---|---|
| FR-001, FR-002 | T009 |
| FR-003, FR-012 | T010, T012 |
| FR-004 | T011, T012 |
| FR-005 | T003, T004 |
| FR-006 | T005, T006 |
| FR-007 | T007, T008 |
| FR-008 | T003, T005, T007 (recorded dev cases, scratch work dir), T015 |
| FR-009 | T003-T008 (mutants), T014 |
| FR-010, SC-005 | T015 |
| FR-011 | T001-T012 (C++/CMake), T013 |
| SC-001 | T009, T010 |
| SC-002 | T011 |
| SC-003 | T003-T008, T014 |
| SC-004 | T004, T006, T008, T014 |

There are no unmapped tasks. T001, T002 and T013 are setup and build.

## Metrics

- 12 FRs, 5 SCs, 15 tasks; coverage 100% (17 of 17).
- Ambiguities: 1 (fixed). Duplications: 0. Critical: 0.

## Next actions

Proceed to /speckit-implement.
