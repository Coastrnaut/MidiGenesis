# Specification Analysis Report: MG-1335

Run 2026-12-22 over spec.md, plan.md, tasks.md, research.md, data-model.md, contracts/guard-tests.md, quickstart.md and
the constitution (3.1.0). Findings were fixed in the same commit as this report.

| ID | Category | Severity | Location(s) | Summary | Fix applied |
|----|----------|----------|-------------|---------|-------------|
| U1 | Underspecification | MEDIUM | tasks.md T002; run_preflight.cmake:191 | T002 said `-DCASES=paid_run_build` runs only the new group, but the script's switch today is `if(NOT CASES STREQUAL "freeze_record")`, so any other CASES value would also run every default case | T002 now generalises the switch: default cases only with empty CASES, each group with empty CASES or its own name |
| N1 | Note | LOW | plan.md Shared with | MG-1334 appends stream cases to the default group of the same script; with U1's switch they keep running in `evidence.run_preflight_selftest` and stay out of both acceptance tests | No change needed; recorded here |

**Coverage Summary**

| Requirement | Tasks | Notes |
|---|---|---|
| FR-001 wrong build refused | T003-T005, T007 | two plants |
| FR-002 dirty tree refused | T005, T007 | |
| FR-003 journal unchanged, no entry | T001, T004 | counted by calls.txt |
| FR-004 run command driven | T004 | |
| FR-005 stop at spend reply | T009, T010, T013 | |
| FR-006 refused row kept, no attempt 2 | T010 | |
| FR-007 429 and non-spend 400 | T011 | |
| FR-008 loopback, mocks | T009, T010 | route `isMock()` true |
| FR-009 spend rules, no key | T010 (test key in no file), T015 | |
| FR-010 fix only on failure | T008, T014 | |
| SC-001..SC-004 | T005, T006, T010, T011, T015 | |

**Constitution alignment**: no conflict. The core is untouched (the Qt program links mg_qtsupport); loopback only; no
resend, no switch; every record a mock; test key only.

**Unmapped tasks**: none. **Duplications**: 0. **Ambiguities after fixes**: 0. **Critical**: 0.

**Metrics**: 10 FRs, 4 SCs, 15 tasks, coverage 100%.

**Next actions**: ready for implement by a build agent (not run here).
