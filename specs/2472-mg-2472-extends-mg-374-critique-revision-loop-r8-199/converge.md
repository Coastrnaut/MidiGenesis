# Outside converge: MG-2472 (critique loop review, extends MG-374)

Date: 2026-12-24 · Commit: fc642405e1 · Batch: batch-04 (outside converge, decision 446 A3, 5b)
Outcome: gaps · Gaps: 6

Code: C = src/orchestration/critique_loop_review.cpp, T = tests/core_standalone/mg2472_critique_review_check.cpp.
No product caller: the functions are used only by T (grep over src/, include/, tests/). The spec's Assumptions place the
CLI surfacing in a split, so every behaviour FR is "not reached" from a CLI command, MCP tool or studio action.

| Item | Caller from entry point | Gate test | User-facing text | Gap |
|---|---|---|---|---|
| FR-001 unmapped_cadence | not reached (C:28 criticMissingContext, only T) | backlog.r8_199.ac01; tier_gate; Passed | none shown to a person | not reached |
| FR-002 constraint resolution | not reached (C:41, only T) | backlog.r8_199.ac02; tier_gate; Passed | none | not reached |
| FR-003 rejected history | not reached (C:67, only T) | backlog.r8_199.ac07; tier_gate; Passed | none | not reached |
| FR-004 reopen refusals | not reached (C:74, only T) | backlog.r8_199.ac07; tier_gate; Passed | error texts C:78, C:79, C:81, C:83 (orch.critique.review.round/kept/patch); codes checked by T, wording not | not reached |
| FR-005 kept/unheard statuses | not reached (C:87, only T) | backlog.r8_199.ac10; tier_gate; Passed | "kept"/"unheard" values, checked by T | not reached |
| FR-006 false chromatic edits | not reached (C:93, only T) | backlog.r8_199.ac11; tier_gate; Passed | none | not reached |
| FR-007 read-only, offline, Qt-free, MG-374 unchanged | n/a (property) | governance.qt_free_core, build.qt_free_core_guard, build.core_only; tier_gate; Passed. MG-374: core.durable_critique_standalone; tier_gate; Passed | none | none |
| SC-001 five ac tests + MG-374 tests | n/a | backlog.r8_199.ac01/ac02/ac07/ac10/ac11; tier_gate; all Passed | none | none |
| SC-002 planted faults | n/a (T013 manual plant, no registered test) | no gate test | none | none (one-off check, not a product promise) |
| SC-003 0 USD, no network | n/a (core library, no provider) | governance.qt_free_core; Passed | none | none |

Gaps
1-6. FR-001..FR-006: library only; no CLI command, MCP tool or studio action calls it (the CLI diagnose surfacing is the
spec's proposed split). Convergence tasks appended to tasks.md (Phase 8).
