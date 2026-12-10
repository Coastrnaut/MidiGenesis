# Analysis: MG-1108 (speckit-analyze, 2026-12-10)

Artifacts: spec.md (FR-001..FR-007, SC-001..SC-004, 2 stories), plan.md, research.md, data-model.md,
contracts/ambient-swell.md, quickstart.md, tasks.md (T001..T009).

## Findings

| ID | Category | Severity | Location | Summary | Disposition |
|----|----------|----------|----------|---------|-------------|
| U1 | Underspecification | MEDIUM | tasks T005(4) | The third-less scenario used a user scale that `Context::scale()` cannot resolve by name (unknown names fall back to major, which has a third) | Fixed: built-in `in_sen` ({0, 1, 5, 7, 10}) with a `D5` chord; added a `blues` case (scale with only the minor third) |
| C1 | Coverage | LOW | spec Edge Cases, contract | Scales with both thirds above the root (chromatic, octatonic_hw) keep the major third; this follows from the major-first rule but is not a separate test | Accepted: the major-first order is covered by scenario 2 (byte-identical major) and the split-third edge case |
| I1 | Inconsistency | LOW | data-model, FR-001 | data-model says "relative to the key tonic", FR-001 says "above the root"; both mean the scale degree set transposed to the key tonic, tested above the swell root | Accepted (same rule; contract table is the reference) |

No CRITICAL or HIGH findings. Constitution: change in mg_core without Qt; RNG order and major output unchanged;
offline; holdout not touched; changed goldens listed (FR-007).

## Coverage

| Requirement | Tasks |
|---|---|
| FR-001 | T002, T006 |
| FR-002 | T005, T007 |
| FR-003 | T003, T005, T006 |
| FR-004 | T006 (only file changed in src/) |
| FR-005 | T003, T004 |
| FR-006 | T005 |
| FR-007 | T008 |
| SC-001..SC-004 | T003..T009 |

Metrics: 7 FR, 4 SC, 9 tasks, coverage 100%, critical 0, high 0, medium 1 (fixed), low 2 (accepted).

Next action: implement.
