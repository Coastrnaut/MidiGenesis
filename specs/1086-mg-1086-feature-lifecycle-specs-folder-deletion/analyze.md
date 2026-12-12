# Analyze report: MG-1086 (run 2026-12-10, /speckit-analyze)

| ID | Category | Severity | Location | Summary | Disposition |
|----|----------|----------|----------|---------|-------------|
| E1 | Coverage | MEDIUM | spec Edge Cases (shallow clone), tasks T007 | the shallow-clone edge case ("status reports blocked, never retired") had no test | Fixed: T007 adds a depth-1 clone of the merged repository; status there must be `blocked` with exit 1 |
| E2 | Coverage | LOW | spec FR-010 | no task states that ordinary ledger commands do not reach the lifecycle code | Fixed: T001 notes the dispatch is only for `spec-lifecycle`; existing ledger tests (unchanged expected outputs) are the guard |
| U1 | Underspecification | LOW | data-model plan `files.path` rule | the plan parser cannot know cited folders, so "starts with the feature's cited folder" is only checkable against the citation file | Accepted: parse checks `specs/` prefix and no `..` (exit 2); apply's re-check rejects any path not in a cited folder (SPEC_UNKNOWN) |
| I1 | Inconsistency | LOW | spec FR-003 vs tasks T009 | FR-003 exempts "the given citation/plan files"; plan takes only a citation file (the plan is its output) | Accepted: plan exempts the citation file; apply's re-check exempts the citation path embedded nowhere, so apply takes `--citations` too (contract updated) |

Coverage: FR-001 T006-T007; FR-002 T009, T012; FR-003 T009, T012; FR-004 T010, T012; FR-005 T011, T014; FR-006 T011-T012;
FR-007 T003; FR-008 T014, T018; FR-009 T016; FR-010 T001; SC-001 T007-T008; SC-002 T012-T013; SC-003 T014-T015;
SC-004 T018. 10/10 FR and 4/4 SC covered.

Constitution: no conflict (C++/CMake only, offline, no network protocol, record preservation enforced by refusal,
planted negatives for every refusal and block code).

Metrics: 10 requirements, 4 success criteria, 18 tasks, coverage 100%, 0 critical, 0 high, 1 medium (fixed), 3 low
(1 fixed, 2 accepted).
