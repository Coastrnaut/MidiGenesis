# Analysis: MG-1610

| ID | Category | Severity | Location | Summary | Fix |
|---|---|---|---|---|---|
| U1 | Underspecification | MEDIUM | tasks planted-author-system | "record with the system author" named no place to change | Plant now names the `author_type` field of the commit event (service.cpp:865) |
| A1 | Ambiguity | LOW | tasks planted-one-commit | With the content check skipped, a later check might refuse the combined change, hiding the plant | Tasks state each refusal asserts its exact code, so a different refusal still fails the test |

Coverage: FR-001 T003(b); FR-002 T003(c); FR-003 T003(a); FR-004 T004(d); FR-005 T004(e); FR-006 (no stored field; area regex);
SC-001 T003; SC-002 T004; SC-003 T007.
Metrics: 6 requirements, 3 success criteria, 8 tasks, coverage 100%, 0 critical, 0 high, 1 medium, 1 low (all fixed).
Constitution: one workspace service, atomic commits, lock refusals proven; Qt-free core test; offline, no provider or spend; no metric rows.
No issues.
