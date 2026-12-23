# Specification Analysis Report: MG-2312

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| R1 | Underspecification | LOW | spec.md FR-009 "locked notes" | Repairs are caller code and could touch locked notes. | Stated as the caller's rules; the check program's repair skips locked notes. No product rule changes. |
| R2 | Coverage | LOW | spec.md SC-002 "as MG-091 did" | The test compares with a second run of the same build, not an older binary. | Acceptable: no draws are added (FR-003); the no-rules lineage log equality covers it. |

**Coverage**: FR-001..FR-003 T003, T006; FR-004..FR-007 T004, T006; FR-008 T005, T006; FR-009 by construction.
SC-001..SC-004 T006, T008.

**Constitution alignment**: no issue. **Metrics**: 9 FR + 4 SC; 8 tasks; coverage 100%; critical 0.

**Next actions**: implement.
