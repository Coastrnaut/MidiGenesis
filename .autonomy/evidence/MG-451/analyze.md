# MG-451 /speckit-analyze report (2026-12-01)

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| I1 | Inconsistency | MEDIUM | spec.md Edge Cases vs plan.md Testing | The spec says an unknown genre is a planner refusal; after MG-447 validation an unknown genre never reaches the planner, so the reachable refusals are invalid brief and imitation request. | Tests cover invalid brief and imitation (T004); planner-side refusals are surfaced generically as composer.plan.brief. |
| U1 | Underspecification | MEDIUM | data-model.md | Tempo statements positioned mid-bar are applied from that bar (estimate). | Documented in Clarifications; the duration is labelled an estimate. |
| C1 | Coverage | LOW | spec.md FR-007 | Keyboard reachability of panel buttons not explicit in T005. | Panel test adds a focus-policy scan. |

Coverage: FR-001 T004/T007; FR-002 T004/T007; FR-003 T004/T005/T008; FR-004 T004; FR-005 T004/T005/T009; FR-006 T004/T005/T009;
FR-007 T005/T009. SC-001..SC-004 in T004/T005.

Constitution alignment: no issues (read-only, Qt-free core, honest estimate label, no provider).

Metrics: 11 requirements, 11 tasks, coverage 100%, ambiguities 1, duplications 0, critical 0, high 0.
