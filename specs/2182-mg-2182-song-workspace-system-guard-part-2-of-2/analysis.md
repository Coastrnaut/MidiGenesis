# Analysis: MG-2182 (speckit-analyze, 2026-12-22)

Artifacts read: spec.md, plan.md, tasks.md, research.md, data-model.md, contracts/guards.md, quickstart.md,
.specify/memory/constitution.md. Findings were fixed in the same commit as this file.

## Findings

| ID | Category | Severity | Location | Summary | Fix |
|----|----------|----------|----------|---------|-----|
| U1 | Underspecification | MEDIUM | tasks.md T004; spec Edge Cases | The edge case "a selection changed back to the confirmed one is the same selection" had no task | T004 now accepts with the first confirmation after Lead -> Lead+Bass -> Lead |
| U2 | Underspecification | MEDIUM | tasks.md T004 | The planted failure described removing code at run time, which a test cannot do | T004 now shows the failure mode on a copy (old hash-only path commits the Bass notes) and names the mutation that the check catches |
| I1 | Inconsistency | LOW | tasks.md T014; analysis/ranking.h:27 | "Minimize" is not an ObjectiveSense value (More, Less, Target) | T014 says sense Less |
| I2 | Inconsistency | LOW | spec Clarifications Q4; data-model.md | The spec says "reference guard's closeness values", data-model gives the `reference_guard.` prefix | Kept: the prefix is the list that implements the clarification; no change |
| C1 | Coverage | LOW | spec FR-009; tasks T016 | Unchanged behaviour is proved only by the regression runs | Kept: T016 runs the named regressions; no extra task needed |

No duplication, no vague adjectives, no placeholders. Constitution: Qt-free core, offline, durable workspace, no
metric meaning changed (I, II, IV, VI): no conflict.

## Coverage

| Requirement | Tasks |
|---|---|
| FR-001, FR-002 | T002, T003, T004, T005 |
| FR-003 | T006, T007 |
| FR-004, FR-005 | T008, T009 |
| FR-006, FR-007 | T010-T015 |
| FR-008 | T004, T006, T008, T014 (offline, nothing written), T016 |
| FR-009 | T002 (old overload kept), T012 (registered measures), T016 |
| SC-001 | T004 | 
| SC-002 | T006 |
| SC-003 | T008 |
| SC-004 | T014 |
| SC-005 | T016 |

Metrics: 9 FR + 5 SC; 17 tasks; coverage 100%; ambiguities 0; duplications 0; critical 0; high 0; findings 5
(2 medium, 3 low), 3 fixed, 2 kept with reason.

## Next

Ready for implement by a build agent. Splits and rulings: plan.md "Splits".
