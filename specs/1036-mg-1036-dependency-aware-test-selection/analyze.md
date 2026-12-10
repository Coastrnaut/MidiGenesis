# Analyze report: MG-1036 (run 2026-12-09, /speckit-analyze)

| ID | Category | Severity | Location | Summary | Disposition |
|----|----------|----------|----------|---------|-------------|
| E1 | Coverage | MEDIUM | spec SC-005, tasks T016 | SC-005 (every non-full row of the real map matches a real test) was only a manual dry run, so a stale real map would go unnoticed | Fixed: T016 adds `test-select --check-map`, called by the fixture check on a fresh listing of the build; contract updated; T001 passes BUILD_DIR/CONFIG |
| U1 | Underspecification | LOW | contracts/test-select.md | `--source-root` was optional with an unclear default | Fixed: required (the listing does not name the source tree) |
| I1 | Inconsistency | LOW | tasks T009 | the planted project is not configured with tests/tiers.cmake, so its tier labels are set directly | Accepted: T009 says so; the real labels come from MG-1014 and are reconciled by build.tiers |
| C1 | Coverage | LOW | spec FR-011 | custody exclusions have no dedicated task | Accepted: the fixture writes only under WORK and the driver reads only SOURCE and BUILD_DIR; no out/ path is named anywhere |
| A1 | Ambiguity | LOW | spec "smoke set" | the smoke set is defined in Clarifications only | Accepted: Clarifications name it as tier T0 `tier_fast`, and FR-005/R6 use that label |

Coverage: FR-001 T008; FR-002 T003-T005; FR-003 T004-T006; FR-004 T010; FR-005 T007, T011-T012; FR-006 T007, T012;
FR-007 T014-T015; FR-008 T007; FR-009 (no preset change) T007; FR-010 T001-T002, T006, T009-T015; FR-011 T009-T015;
SC-001 T009; SC-002 T011-T012; SC-003 T015; SC-004 T012; SC-005 T016. 11/11 FR and 5/5 SC covered.

Constitution: no conflict (C++/CMake only, offline, test-first, honest not-run/incomplete, SKIPPED never a pass).

Metrics: 11 requirements, 5 success criteria, 18 tasks, coverage 100%, 0 critical, 0 high, 1 medium (fixed), 4 low
(1 fixed, 3 accepted).
