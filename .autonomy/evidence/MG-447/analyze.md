# MG-447 /speckit-analyze report (2026-12-01)

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| F1 | Inconsistency | MEDIUM | spec.md US2 vs tasks T010 | The spec says "start action"/"Plan song" interchangeably; the button label must be one term. | Use "Plan song" in UI and tests (applied in tasks wording). |
| U1 | Underspecification | MEDIUM | spec.md FR-006, tasks T010 | The exact user-facing sentence for a failed save is not fixed. | Panel message names "brief not saved; nothing was started" (T010). |
| C1 | Coverage | LOW | spec.md FR-009 | Keyboard reachability covered only via accessible-name scan and focus order in T005. | Accept: T005 checks focus policy of every control. |
| A1 | Ambiguity | LOW | data-model.md | "key-shaped token" defined by example only. | Reuse the repo's existing rule (token starting with `sk-`, any case), as MG-378 does. |

Coverage: FR-001 T003/T007; FR-002 T004/T007; FR-002a T004/T009; FR-003 T004/T005; FR-004 T004/T008; FR-005 T004/T009/T010;
FR-006 T004/T005/T010; FR-007 T004/T011; FR-008 T004/T009; FR-009 T005/T008. SC-001..SC-004 in T004/T005.

Constitution alignment: no issues (core Qt-free, offline, test-first, no mock-as-real claims).

Metrics: 11 requirements, 13 tasks, coverage 100%, ambiguities 1, duplications 0, critical 0, high 0.
