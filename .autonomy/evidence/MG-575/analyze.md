# Specification Analysis Report: MG-575 AI composer guide (2026-12-01)

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| D1 | Constitution | MEDIUM | plan.md Constitution Check (V) | Constitution V names Debug and Release builds per gate; this documentation feature skips native builds. | Accepted: owner speed rule 2026-11-30 (documentation features skip native builds; the lead gate and CI compile Debug). Recorded, no change. |
| C1 | Coverage | LOW | checklists/guide-accuracy.md CHK022 | Keyboard access of described controls is not a requirement. | The guide mentions keyboard reachability only where the controls' own features state it; no new requirement. |
| A1 | Ambiguity | LOW | spec.md SC-004 vs contract | SC-004 "at least 6 classes"; the contract lists 12. | Consistent (12 >= 6); no change. |
| I1 | Inconsistency | LOW | data-model.md vs spec.md Key Entities | Data model lists 13 sections; spec lists FR-001..FR-009 plus source facts. | Data model is the refinement; sections map to FRs plus surfaces, limitations and related guides. No change. |
| U1 | Underspecification | LOW | tasks.md T014 | The MG-572..574 "link only if present" rule is not restated. | T014 follows FR-012; the checker's `link` rule fails on a missing target, so a premature link cannot pass. |

Duplicated authorities: none. The guide summarises provider-operations.md and links it; facts trace to the single
implementations (workspace service, provider factory, consent rule). Unsafe defaults: none; the guide states the
offline default, the loopback consent exemption (with the opt-in to require it) and no silent fallback.

## Coverage Summary

| Requirement | Has Task? | Task IDs |
|---|---|---|
| FR-001 | yes | T006, T007 |
| FR-002 | yes | T008, T009 |
| FR-003 | yes | T008, T009 |
| FR-004 | yes | T012 |
| FR-005 | yes | T006, T007 |
| FR-006 | yes | T006, T007 |
| FR-007 | yes | T010, T011 |
| FR-008 | yes | T010, T011 |
| FR-009 | yes | T013 |
| FR-010 | yes | T002-T005, T015, T016 |
| FR-011 | yes | T003, T015 |
| FR-012 | yes | T014 |
| FR-013 | yes | T008 |
| FR-014 | yes | T003 |
| SC-001..SC-005 | yes | T003, T004, T015, T016 |

Unmapped tasks: T001, T017 (process). Metrics: 14 FR + 5 SC, 17 tasks, coverage 100%, ambiguity 1 (low),
duplication 0, critical 0, high 0. Next action: proceed to implement.
