# Analyze: MG-1147 (2026-12-10)

Artifacts: spec.md (FR-001..FR-013, SC-001..SC-005, US1-US3), plan.md, research.md, data-model.md, contracts/ (3),
quickstart.md, tasks.md (T001-T018). Constitution 2.3.0.

## Findings

| ID | Category | Severity | Location(s) | Summary | Resolution |
|----|----------|----------|-------------|---------|------------|
| E1 | Coverage | HIGH | spec FR-010; tasks T006/T009 | The quiet-window and bin-root refusal at this feature's two entry points (mock F16 run, replay) had no test here; the plan only pointed at MG-1145's guard tests. | Resolved: T006 (i) and T009 (f) plant an active quiet-window state and a bin-root path at both entry functions; plan coverage table updated. |
| E2 | Coverage | HIGH | spec FR-002 ("any scope"); tasks T006 | Only the cross-cell cache was tested; the within-cell part of FR-002 (clarification: same call twice in one attempt recomputes) had no test. | Resolved: T006 (h) asserts the handler runs twice for the same call in one attempt. |
| C1 | Underspecification | MEDIUM | tasks T005; plan R7 | The GEN dispatch seam is owned by MG-1145/MG-1146, whose plans are not yet written; exact file and type names may differ. | Kept: divergence note in research R7; implement follows the landed names. |
| C2 | Coverage | MEDIUM | spec Edge Cases ("a tool that cannot be replayed is not offerable") | No task here; offerability is decided by MG-1145's census (its FR-009 not-offerable list). | Kept: owned by MG-1145; T006 (a) would expose an unseeded tool as a replay mismatch. |
| D1 | Constitution | MEDIUM | constitution V (Debug and Release); tasks T016 | Agent tasks build Release only. | Kept: CLAUDE.md speed rules (agents Release only; the batch gate and CI cover the rest). |
| F1 | Inconsistency | MEDIUM | plan, tasks (test names) | New `gen.*` test prefix registered from tests/core/CMakeLists.txt, where tests are usually `core.*`. | Kept: names come from the allocation row acceptance; implement checks the governance test-name rules and registers the names as given. |
| F2 | Inconsistency | LOW | spec header vs plan header | Spec says branch `round8/specs-p0-batch1`, plan `round8/specs-w1147`. | Resolved 2026-12-10: spec and plan headers both name `round8/specs`; implement branch named at bind. |
| B1 | Ambiguity | LOW | plan Performance Goals | "under 30 s" is a guide, not a requirement. | Kept. |

## Coverage

| Requirement | Tasks |
|---|---|
| FR-001 | T006, T007 |
| FR-002 | T005, T006 (c, h) |
| FR-003 | T002, T006 |
| FR-004 | T006 (g) |
| FR-005 | T009, T010 |
| FR-006 | T009, T011, T012 |
| FR-007 | T009 (d), T011 |
| FR-008 | T013, T014 |
| FR-009 | T013, T015 |
| FR-010 | T006 (i), T008, T009 (f), T012 |
| FR-011 | T006, T009, T012 |
| FR-012 | T004, T006 (d, e), T007 |
| FR-013 | T013 (f), T014 |
| SC-001..SC-004 | T006, T009, T013 |
| SC-005 | T001, T009 (e), T016 |

Unmapped tasks: none (T017 Qt-free, T018 converge are cross-cutting).

## Metrics

Requirements 13 FR + 5 SC; tasks 18; coverage 100%; ambiguity 1 (LOW); duplication 0; CRITICAL 0; HIGH 2, both
resolved; MEDIUM 4 kept; LOW 2 (F2 resolved 2026-12-10, B1 kept).

## Next actions

Ready for /speckit-implement once MG-1145, MG-1146, MG-1134, MG-1133 and MG-1101 are merged (or against stubs with a
divergence note). Checklists: requirements 16/16, gen-adapter 26/26.
