# Specification Analysis Report: MG-1120

Read-only cross-check of spec.md, plan.md and tasks.md (2026-12-10).

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| A1 | Ambiguity | MEDIUM | FR-002, SC-001, T005 | The planted drift case seeds 40 positions per class over the manuscript text; a shorter manuscript can move seeded positions, so equal raw counts may not hold even when the check is correct. | Lead default at implement: compare the verdict per case and the rate "every planted edit caught, every benign edit passed" (as the test asserts today); record the counts, and treat a count change caused only by text length as a wording note, not a failure. |
| D1 | Data | LOW | T002 | The fixture copies research text into tests/. | Bytes are a verbatim cut, never edited (FR-005); remove the fixture once T009 runs on the real file, or keep it as the regression input. |
| U1 | Underspecification | LOW | Edge Cases | A renamed `## 5. Results` is handled by a wording note; the drift test fails DRF-026 until then. | Acceptable: the failure is loud and the anchor change is research-visible. |

**Coverage Summary**

| Requirement | Has Task? | Task IDs |
|-------------|-----------|----------|
| FR-001 | Yes | T006, T007 |
| FR-002 | Yes | T004, T005 |
| FR-003 | Yes | T001, T006 |
| FR-004 | Yes | T003, T008 |
| FR-005 | Yes | T002 |
| FR-006 | Yes | T004, T008 |
| FR-007 | Yes | T003-T008 |
| SC-004 | Yes | T007 |

**Constitution alignment**: no conflicts.

**Unmapped tasks**: none (T009, T010 close and verify).

**Metrics**: 7 FR, 4 SC, 10 tasks, coverage 100%, ambiguity 1, duplication 0, critical 0.

**Next actions**: no critical issues; A1's default is recorded for the implementer.
