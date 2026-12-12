# Analyze report: MG-1051 (run 2026-12-09, /speckit-analyze)

| ID | Category | Severity | Location | Summary | Disposition |
|----|----------|----------|----------|---------|-------------|
| I1 | Inconsistency | MEDIUM | spec FR-007/FR-008, data-model | a tag decision required a complete verdict, which contradicts the owner's 2026-12-08 pre-release tag approval made before any checklist existed; RR4 only needs the owner record | Fixed: FR-007 and the data model separate merge/release (complete + authorization) from tag (owner record for that tag and candidate only) |
| U1 | Underspecification | LOW | spec FR-001 | the per-area required kinds are not listed in the spec | Accepted: the data file (T003) defines them and `--validate` enforces the schema; the spec names the areas, statuses and recorder rule |
| U2 | Underspecification | LOW | contract | decision line without `--action` | Fixed in the data model: it reports merge |
| C1 | Coverage | LOW | FR-012 | MG-571 unchanged needs a regression run | Covered: T014 runs `^governance\.release_readiness` |

Coverage: FR-001 T003-T004; FR-002 T004, T009; FR-003 T005; FR-004 T005-T008; FR-005 T005-T006, T008; FR-006 T009-T010;
FR-007 T011-T013; FR-008 T011-T013; FR-009 T007-T008; FR-010 T009; FR-011 T006, T008, T010, T012-T013; FR-012 T014;
SC-001 T006, T008; SC-002 T006, T008; SC-003 T012-T013; SC-004 T004, T001. 12/12 FR, 4/4 SC.

Constitution: no conflict. Metrics: 12 FR, 4 SC, 15 tasks, coverage 100%, 0 critical, 0 high, 1 medium (fixed),
3 low (1 fixed, 2 accepted/covered).
