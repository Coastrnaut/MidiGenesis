# Specification Analysis Report: MG-2516

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| S1 | Coverage | LOW | spec.md US1 AS5 "counts are shown"; tasks.md T005 | Counts appear only when something is unsupported (FR-005), while AS5 says "shown". | Read AS5 with FR-005: the count line appears when at least one item is unsupported; the counts are always on the record (`unsupportedFindings`, `summaryChecks`). |
| S2 | Coverage | LOW | spec.md Edge Cases (modified note) | Not named in T006. | Add a modified note moved across bars to the fixture (second candidate). |

**Coverage**: FR-001..FR-004 T003, T004, T006; FR-005 T005, T006; FR-006 T006 (events); FR-007 T005 wording.
SC-001..SC-004 T006; plus T008 for unchanged MG-455 readers.

**Constitution alignment**: no issue. **Metrics**: 7 FR + 4 SC; 8 tasks; coverage 100%; critical 0.

**Next actions**: proceed to implement; apply S2 in T006 if the fixture helper allows a moved note, otherwise cover it
through a long added note and record the limit.
