# Specification Analysis Report: MG-3012

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| E1 | Coverage | MEDIUM | spec.md FR-002; tasks.md T004 | The test plants stale, sibling_approved, applied, unknown and person_only; legacy, orphan, altered, reserved and the chart patch codes are not planted | They share the same code path as Apply (one check list, T002/T003); plant `candidate.reserved` through a held reservation if the store allows it, else record as covered by the existing candidate store/flow tests |
| I1 | Inconsistency | LOW | spec.md FR-006; plan.md Summary | FR-006 says "after re-reading", while Apply checks the actor before re-reading | Both follow Apply's order (actor, re-read, the rest); wording only |

**Coverage Summary Table:**

| Requirement Key | Has Task? | Task IDs | Notes |
|-----------------|-----------|----------|-------|
| FR-001 | Yes | T001, T003 | |
| FR-002 | Yes | T003, T004 | see E1 |
| FR-003 | Yes | T004, T006 | |
| FR-004 | Yes | T002, T004 | |
| FR-005 | Yes | T007, T008 | |
| FR-006 | Yes | T003 | |
| SC-001..SC-004 | Yes | T004, T006, T008 | |

**Constitution Alignment Issues:** none (Apply stays the only path to the song; Qt-free; offline).

**Unmapped Tasks:** none.

**Metrics:** 6 FRs, 4 SCs, 8 tasks, coverage 100%, ambiguities 0, duplications 0, critical 0.

## Next Actions

No critical issues; proceed to `/speckit-implement`, handling E1 in T004.
