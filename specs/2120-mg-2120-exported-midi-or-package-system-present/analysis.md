# Specification Analysis Report: MG-2120

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| R1 | Risk | MEDIUM | spec.md FR-004; tasks.md T004 | Keeping the first copyright event changes the import report of foreign files that carry one (one fewer unsupported meta warning). | Intended (the licence of other programs' files is kept too). T012 runs the import and round-trip tests; any pinned report is updated with a note. |
| U1 | Underspecification | LOW | tasks.md T007 | "Planted overlap song" not named. | Use the committed fixture `tests/fixtures/r6_export/planted.mgproj` (MG-648), which has same-key overlaps. Fixed in T007. |

**Coverage**

| Requirement | Tasks |
|---|---|
| FR-001 | T005, T006 |
| FR-002 | T002, T003, T006 |
| FR-003 | T002, T006 |
| FR-004 | T004, T006 |
| FR-005 | T007 |
| FR-006 | T008, T009, T011 |
| FR-007 | T010, T011 |
| FR-008 | T012 (existing hash tests) |

**Constitution**: no issues. **Unmapped tasks**: none.
**Metrics**: 8 requirements, 12 tasks, 100% coverage, 0 ambiguities, 0 duplications, 0 critical, 0 high.
**Next**: implement.
