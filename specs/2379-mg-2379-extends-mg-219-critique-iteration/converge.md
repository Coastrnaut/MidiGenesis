# Converge (first look, the group 4 builder): MG-2379

Date: 2026-12-24. Commit: 5ae0ef074e (build-4.log; tests in group-logs/g4/test-all-1.log, 87 of 87 passed). Outcome: gaps. Known condition (group brief rule 8): the acceptance text is to be amended
first (AC-4 moved to MG-3888); not claimed done. The converge that counts is the outside reader's (5b).

Code: src/orchestration/critique_iteration.cpp (decideIterationRound, iterationCollateralNotes, paretoNonDominated,
minimalCandidateRound, validateIterationOptions). Entry point: `midigenesis_ws studio lab critique-loop` src/evolution/lab_commands.cpp:835-839
calls iterateCritique with defaults only; no command, MCP tool or window sets the opt-in policies.
T = tests/core_standalone/mg2379_iteration_policies_check.cpp (backlog.r8_106.ac01/ac02/ac03/ac05, tests/core/CMakeLists.txt:309-317).

| Item | (a) Caller from a product entry point | (b) Gate test (result) | Gap |
|---|---|---|---|
| FR-001 collateral bound | decideIterationRound; option never set by ENTRY | backlog.r8_106.ac01 pass | not reached |
| FR-002 minimal candidate | minimalCandidateRound; not in the lab command's output | backlog.r8_106.ac01 pass | not reached |
| FR-003 new-finding policy | decideIterationRound; not set by ENTRY | backlog.r8_106.ac02 pass | not reached |
| FR-004 obligations | decideIterationRound; not set by ENTRY | backlog.r8_106.ac03 pass | not reached |
| FR-005 decision reads measured reports only | iterateCritique (ENTRY, defaults) | backlog.r8_106.ac03 pass | none |
| FR-006 Pareto record | paretoNonDominated; not set by ENTRY | backlog.r8_106.ac05 pass | not reached |
| FR-007 planted reports decided without a loop | decideIterationRound | backlog.r8_106.ac01..ac05 pass | none |
| FR-008 defaults byte-identical, options validated | validateIterationOptions; ENTRY defaults | backlog.r8_106.ac05, test_orch_iteration pass | none |
| FR-009 reason order | decideIterationRound | backlog.r8_106.ac01..ac03 pass | none |
| SC-001..SC-003 | as above | as above | as FR-001 |

## Gaps
- FR-001..FR-004, FR-006: the policies have no product switch (lab critique-loop has no option for them).
