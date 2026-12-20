# Specification Analysis Report: MG-1558

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| C1 | Coverage | LOW | spec.md FR-008, tasks.md | Display-only rule has no dedicated task; it holds by design (no write path is added). | T008 also checks that the settings file gains no colour key. |
| F1 | Consistency | LOW | data-model.md, contract | highlightedText is read but not drawn. | Documented as kept for completeness; no change. |

## Coverage

| Requirement | Has task? | Task IDs |
|-------------|-----------|----------|
| FR-001 background | yes | T002, T003, T005, T008 |
| FR-002 text and grid | yes | T002, T003, T008 |
| FR-003 selection | yes | T002, T005, T008 |
| FR-004 cursor | yes | T002, T008 |
| FR-005 unchanged when off | yes | T007, T008 (and existing test_theme_tokens) |
| FR-006 live switch | yes | T007, T008 |
| FR-007 notes unchanged | yes | T004 |
| FR-008 display only | yes (by design) | T008 |
| SC-001, SC-002 | yes | T008, T004 |

Constitution: no conflict (Qt-free mapping in mg_core, no network, nothing stored).

Metrics: 8 FR + 2 SC; 11 tasks; coverage 100%; ambiguities 0; duplications 0; critical 0.

Next: proceed to implement.
