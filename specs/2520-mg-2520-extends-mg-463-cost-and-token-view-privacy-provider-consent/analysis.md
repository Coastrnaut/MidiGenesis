# Analysis: MG-2520 part 1

| ID | Category | Severity | Location | Summary | Recommendation |
|----|----------|----------|----------|---------|----------------|
| I1 | Inconsistency | MEDIUM | spec US2 scenario 1, T004 | "the rows of story 1 with 2 completed attempts": the story 1 rows hold one completed attempt (the reservation one is uncertain). | T004's denominator mode adds a second completed row to the story 1 rows and states the expected figure from those rows. |
| C1 | Coverage | LOW | spec Edge Cases, T003 | Open attempts in the reservation bucket and a completed attempt without reported usage are not named in T003. | Add both rows to the attribution mode. |

Coverage: FR-001..FR-006, SC-001..SC-003 map to T002-T004. Constitution: no conflict. Metrics: 6 FR, 3 SC, 5 tasks, 100% coverage, 0 critical, 0 high, 1 medium, 1 low. Both are folded into T003/T004 at implement.
