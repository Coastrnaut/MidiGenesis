# Analyze report: MG-1050 (speckit-analyze Skill, 2026-12-09)

Artifacts: spec.md, plan.md (+ research, data model, contract, quickstart), tasks.md (T001-T014), constitution.

## Findings

| ID | Category | Severity | Location | Summary | Disposition |
|----|----------|----------|----------|---------|-------------|
| I1 | Inconsistency | MEDIUM | tasks T005 vs MG-1049 contract manifest | Adding the `compare-number` case changes MG-1049's pinned contract files; the manifest would go stale | Fixed: T005 regenerates `manifest.sha256` and keeps `oracle.theory_contract` green |
| C1 | Coverage | LOW | FR-005, T006 | The development set may contain no rejected passages, so the rejection comparison could be vacuous | Fixed in T006: the rejection count is reported; refusals are covered by MG-1049's exit-code rows |
| U1 | Underspecification | LOW | T006 frozen-list check | The protocol's sha256 block format is taken from how the reference's own `frozen` mode reads it | Accepted: reading the reference test is allowed (Python side, not product) |
| A1 | Ambiguity | LOW | SC-001 "target 0 fallback runs" | A target, not a pass condition | Accepted: the pass condition is 0 failures; fallback runs are reported |
| D1 | Constitution | LOW | principle V Debug build | Agents build Release only | Accepted: owner speed rule; gate and CI build Debug |

No CRITICAL or HIGH findings.

## Coverage

| Requirement | Tasks |
|---|---|
| FR-001 grid parity | T006, T007 |
| FR-002 fallback | T005, T006 |
| FR-003 pre-checks | T006 |
| FR-004 mutation non-vacuity | T006 |
| FR-005 rejections | T006 |
| FR-006 `--oracle` | T008 |
| FR-007 registration | T009 |
| FR-008 boundary | T002-T004, T010, T011 |
| FR-009 product link denied | T013 (`governance.oracle_independence`) |
| FR-010 invariant map | T012 |
| FR-011 no product/Python/fixture change | T014 |
| FR-012 committed inputs only | T006, T010 (inputs named), T014 |
| SC-001..SC-005 | T007, T009, T011, T013, T014 |

Metrics: 12 FR, 5 SC, 14 tasks; coverage 100%; ambiguities 1 (accepted); duplications 0; critical 0.

## Next actions

Implement after MG-1049 is done in this branch.
