# Analysis: MG-2288 (speckit-analyze, 2026-12-22)

| ID | Category | Severity | Location | Summary | Fix |
|----|----------|----------|----------|---------|-----|
| I1 | Inconsistency | MEDIUM | tasks T002 | The CLI pass pattern assumed key order (`id` before `closer_to`) and no spaces; the JSON writer's order and spacing were not checked. | Fixed: order-free patterns; per-row values stay in ac01. |
| A1 | Ambiguity | LOW | tasks T002 fixture | The MGL fixture relies on notes carrying motif ids; if the MGL motif form does not set them, the row's source is `degrees` (FR-003) and the outcome is the same. | Kept; FR-003 covers both sources. |

Coverage: FR-001 T007/T002, FR-002 T003/T006, FR-003 T006/T005, FR-004 T004/T005, FR-005 T009, SC-001 T005, SC-002 T009.
7/7 covered. Constitution: Qt-free core, original-only training, offline, no registry or CHART change; no conflict.
Metrics: 5 FR + 2 SC, 9 tasks, coverage 100%, critical 0, high 0. No split (about 2 h).
