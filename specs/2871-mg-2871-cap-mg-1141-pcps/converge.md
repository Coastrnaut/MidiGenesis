# Converge (first look, the group 4 builder): MG-2871

Date: 2026-12-24. Commit: 5ae0ef074e (build-4.log; tests in group-logs/g4/test-all-1.log, 87 of 87 passed). Outcome: gaps. Known condition (group brief rule 8): the acceptance text is to be amended
first; not claimed done. The converge that counts is the outside reader's (5b).

Code: src/orchestration/truncation_diagnosis.cpp; no file outside it includes truncation_diagnosis.h, so no command, MCP tool or
window reaches it. T = tests/core_standalone/mg2871_truncation_diagnosis_check.cpp (backlog.mg2871.*, tests/privacy_provider_r7.cmake, the block "mg2871").

| Item | (a) Caller from a product entry point | (b) Gate test (result) | Gap |
|---|---|---|---|
| FR-001..FR-004 reply diagnosis | truncation_diagnosis.cpp; not reached | backlog.mg2871.ac01 pass | not reached |
| FR-005, FR-006 batch report, lineages | truncation_diagnosis.cpp; not reached | backlog.mg2871.ac02 pass | not reached |
| FR-007, FR-008 fallback record, stage lines | truncation_diagnosis.cpp; not reached | backlog.mg2871.ac03 pass | not reached |
| FR-009 the three tests | - | backlog.mg2871.* pass | none |
| SC-001..SC-004 | as above | as above | not reached |

## Gaps
- FR-001..FR-008: library only (no product caller).
