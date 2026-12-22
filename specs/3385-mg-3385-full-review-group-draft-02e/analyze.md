# Specification Analysis Report: MG-3385

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| C1 | Coverage | MEDIUM | spec FR-002; tasks | Validation of a bad "sources" value has no named check. | Add to T009's check: a plan with "sources": {"tempo": "explicit"} and {"meter": "guessed"} is refused with plan.sources; one without loads. |
| U1 | Underspecification | LOW | spec Edge Cases | "a two-minute" vs "two minutes" both read; "two and a half minutes" reads nothing (no rule for halves). | Keep; stated in Edge Cases list (no halves). |

**Coverage**: FR-001 T004/T005; FR-002 T003 (+C1); FR-003 T007/T009; FR-004 T006/T011; FR-005 T006/T008/T011; FR-006 T010/T011; FR-007 T009 (replay), T012. SC-001..003 covered. 100% coverage.

**Constitution Alignment Issues:** none. **Unmapped Tasks:** none.

**Metrics:** 8 requirements, 12 tasks, coverage 100%, ambiguity 0, duplication 0, critical 0.

**Next Actions:** implement with C1 applied.
