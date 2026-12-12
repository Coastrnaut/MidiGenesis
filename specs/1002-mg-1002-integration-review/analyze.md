# Specification Analysis Report: MG-1002

Produced by `/speckit-analyze` (Skill tool) on 2026-12-09 over spec.md, plan.md, tasks.md and the constitution,
before any implementation of MG-1002.

| ID | Category | Severity | Location(s) | Summary | Disposition |
|----|----------|----------|-------------|---------|-------------|
| A1 | Ambiguity | MEDIUM | spec SC-002 | "objects-in-use" is not measurable; the tests snapshot refs, HEAD, index and work tree | Fixed: SC-002 names refs, HEAD, index and working tree |
| C1 | Coverage | LOW | spec FR-010, tasks T011 | Evidence naming relies on T011 | Accepted: T011 cites FR-010 |
| F1 | Inconsistency | LOW | plan structure vs tasks T002 | Registration lives in the repo_check batch folder although the drivers are under tests/governance/r8 | Accepted: documented in the plan (S11 belongs to MG-1004 first); the batch file is the group's own |
| U1 | Underspecification | LOW | spec US3 scenario 1 | `cherry-picks: OK` line appears only when a restricted ref is given | Accepted: contracts/cli.md states it |

No duplication, no placeholder, no constitution conflict (CMake and git only, offline, read-only, test-first).

## Coverage summary

| Requirement | Task(s) |
|---|---|
| FR-001 | T001, T003 |
| FR-002 | T004, T005 |
| FR-003, FR-004 | T006, T007 |
| FR-005, FR-006 | T008, T009 |
| FR-007 | T005 |
| FR-008 | T001, T004, T006, T008 |
| FR-009 | T010 |
| FR-010 | T011 |
| SC-001..SC-004 | T004-T010 |

## Metrics

- Requirements: 10 FR + 4 SC = 14; tasks: 12; coverage 100%
- Ambiguities 1 (fixed); duplications 0; critical 0; high 0

## Next actions

Proceed to `/speckit-implement`.
