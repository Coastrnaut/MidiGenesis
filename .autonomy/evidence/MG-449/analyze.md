# MG-449 /speckit-analyze report (2026-12-01)

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| I1 | Inconsistency | MEDIUM | spec.md Edge Cases vs Clarifications Q3 | The edge case says the previous brief "is not lost because the draft is only replaced after the musician confirms"; Q3 adds that undeclared fields are cleared. Consistent, but the edge case should mention clearing. | Follow Clarifications Q3 (authoritative); tests T005 check exact replacement. |
| D1 | Duplication | LOW | spec.md, plan.md | "Template" names collide with the MG-442 arrangement template panel's object names in the capability map. | Use the `promptTemplate*` object-name prefix for this panel (applied in the implementation). |
| A1 | Ambiguity | LOW | spec.md FR-005 | "instruction-override phrases" are a fixed list; the spec states this is a content rule, not a guarantee (S439/S441). | Keep as documented. |

Coverage: FR-001 T004/T007; FR-002 T004/T010; FR-003 T004/T007; FR-004 T004/T007; FR-005 T004/T009; FR-006 T005/T008;
FR-007 T005/T008. SC-001..SC-004 in T004/T005.

Constitution alignment: no issues (no artist imitation, original text, Qt-free core, offline).

Metrics: 11 requirements, 12 tasks, coverage 100%, ambiguities 1, duplications 1, critical 0, high 0.
