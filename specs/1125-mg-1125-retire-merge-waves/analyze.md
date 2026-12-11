# Specification Analysis Report: MG-1125

Read-only cross-check of spec.md, plan.md and tasks.md (2026-12-10).

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| S1 | Size | MEDIUM | plan Complexity, T005-T013 | About 390 rows in owner-paced waves are far over the 3 h rule. | Split at allocation: T001-T004 (check) as one id; waves recorded under this id. |
| D1 | Dependency | MEDIUM | T006, test map | The per-wave count record uses MG-1126's `docs-count --record`, but MG-1126 depends on MG-1125. | Clarification 4 applies: before MG-1126 lands, use MG-1099's counting-rule tool and let MG-1126 recount at the end. Not a cycle. |
| C1 | Consistency | LOW | Context (R20 3 "then retire") | R20 merge rows also retire after absorption; the wave row lists one disposition. | Record them as `merge` with the target; the absence check covers the retire part. |
| G1 | Governance | LOW | T010, T013 | CLAUDE.md merges touch the file both sessions use; research-lead content goes through research. | Covered by FR-006; noted for the reviewer. |

**Coverage Summary**

| Requirement | Has Task? | Task IDs |
|-------------|-----------|----------|
| FR-001 | Yes | Dependencies, T008 |
| FR-002 | Yes | T001, T003, T005, T008 |
| FR-003 | Yes | T002-T004 |
| FR-004 | Yes | T006 |
| FR-005 | Yes | T006 |
| FR-006 | Yes | T010, T013 |
| FR-007 | Yes | T003, T011 |
| FR-008 | Yes | T013 |
| FR-009 | Yes | T006 |
| FR-010 | Yes | T012 |
| FR-011 | Yes | T006 |
| FR-012 | Yes | T005, T014 |

**Constitution alignment**: no conflicts.

**Unmapped tasks**: none.

**Metrics**: 12 FR, 5 SC, 14 tasks, coverage 100%, ambiguity 0, duplication 0, critical 0.

**Next actions**: no critical issues; S1 for the lead at allocation.
