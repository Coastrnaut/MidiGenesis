# Analysis: MG-1626

| ID | Category | Severity | Location | Summary | Fix |
|---|---|---|---|---|---|
| A1 | Ambiguity | HIGH | tasks.md planted faults (`planted-zero-length`) | The fault was not stated so that a test could catch it | Replaced by `planted-end-inclusive` with fixture note D ending exactly at the region start |
| C1 | Coverage | MEDIUM | spec Edge Cases (locked item named once) vs T006 | No fixture item for the locked case | T006 adds note E inside a time lock and expects it named once |

Coverage: FR-001 T003, T004, T006; FR-002 T003, T004, T006; FR-003 T006 (note B keeps its length); FR-004 T006 (whole-song
merge) and the area regex (existing merge checks). SC-001..SC-003 T006. Metrics: 4 requirements, 3 success criteria,
9 tasks, coverage 100%, 0 critical, 1 high (fixed), 1 medium (fixed), 0 low.
Constitution: Qt-free; offline; no provider, spend or metric rows; staging writes nothing; stored versions unchanged.
Song kinds: workspace songs (region merges exist only there).
Not on main: selective_merge.cpp:657-712 ignores items starting before the region without naming them.
