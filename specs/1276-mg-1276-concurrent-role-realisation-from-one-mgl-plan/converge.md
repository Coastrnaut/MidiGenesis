# Converge (first look, the group 4 builder): MG-1276

Date: 2026-12-24. Commit: 5ae0ef074e (build-4.log; tests in group-logs/g4/test-all-1.log, 87 of 87 passed). Outcome: gaps (not reached from a product entry point). The converge that counts is the
outside reader's (group brief 5b).

Code: src/orchestration/concurrent_realisation.cpp:165 runConcurrentRealisation (jobs :68, batches :218 and :244 through
runParallelBatch, arm song :93). T = tests/workspace/concurrent_realisation/concurrent_realisation_check.cpp
(core.concurrent_realisation, tests/workspace/CMakeLists.txt:436). No CLI command, MCP tool or studio action calls
runConcurrentRealisation: it is an experiment library, reached only by T.

| Item | (a) Caller from a product entry point | (b) Gate test (result, log) | Gap |
|---|---|---|---|
| FR-001 one plan, provider, options | :165; not reached | core.concurrent_realisation (T ac1) pass | not reached |
| FR-002 refusals before any call | :165 (orch.realise.not_offline, orch.realise.plan) | same (T:132-138, 0 sends) pass | not reached |
| FR-003 concurrent arm, one job per track | :218 | same (T:101-108, 3 calls) pass | not reached |
| FR-004 single arm, one request | :244 | same (T:109) pass | not reached |
| FR-005 per-track scores and merge check | :93 | same (T:101-110, planted fifths found) pass | not reached |
| FR-006 dry plan | :165 | same (T:129-130) pass | not reached |
| FR-007 stable JSON and digest | report digest | same (T:118-120) pass | not reached |
| SC-001..SC-004 | as above | same pass | not reached |

## Gaps
- FR-001..FR-007: library only; an entry point (an experiment command) needs its own id and is reported to the lead.
