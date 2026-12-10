# Analyze report: MG-1087 (run 2026-12-10, /speckit-analyze)

| ID | Category | Severity | Location | Summary | Disposition |
|----|----------|----------|----------|---------|-------------|
| E1 | Coverage | MEDIUM | spec FR-005, tasks T007-T008 | the TL-009 change must keep the real snapshot behaviour; only a planted proof was tasked | Fixed: T011 runs `governance.r6_test_lists_per_area` on the real build as the unchanged-behaviour guard (empty real table drops nothing) |
| I1 | Inconsistency | LOW | spec FR-007 vs T007 | FR-007 forbids changing real registrations, T007 edits the TL-009 script | Accepted: the script is a check, not a registration; FR-005 mandates the edit, and with the empty real table its result is unchanged |
| C1 | Coverage | LOW | spec FR-008 | no explicit task for "no process, no network" | Accepted: T002/T003/T005 implement the check inside mg_repo_check, whose checks start no process; the review at converge confirms no process call |
| A1 | Ambiguity | LOW | data-model historical_paths | "repository-relative" not validated beyond non-empty | Accepted: absence is allowed by design (AC01); a BAD is raised for an empty string or an absolute/`..` path |

Coverage: FR-001 T001-T002; FR-002 T002-T005; FR-003 T003-T004; FR-004 T003-T004; FR-005 T006-T008; FR-006 T004-T005,
T008; FR-007 T001, T012; FR-008 T002; SC-001 T004, T010; SC-002 T008, T010; SC-003 T009-T010; SC-004 T012. 8/8 FR and
4/4 SC covered.

Constitution: no conflict (C++/CMake, offline, no real record edited, planted negatives for every defect).

Metrics: 8 requirements, 4 success criteria, 12 tasks, coverage 100%, 0 critical, 0 high, 1 medium (fixed), 3 low
(accepted).
