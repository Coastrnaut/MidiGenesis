# Analysis: MG-3331 (2026-12-22)

## Findings

| ID | Category | Severity | Location | Summary | Fix applied |
|----|----------|----------|----------|---------|-------------|
| U1 | Underspecification | HIGH | spec US2 scenario 3, tasks T007 | The `rounded` case used a whole-number value of 2.2 against 2.7, but plan set's five controls take 0..1 (0..2 for velocity), and no engine reads them as whole numbers. The case could not occur | The scenario is rewritten. Every track now shows the requested and effective values for A and B from the arrangement cells, with the step (override, ramp, truncated). `rounded` is checked through a planted EngineParamFn seam. Spec, plan, data model and tasks updated |
| I1 | Inconsistency | MEDIUM | tasks T003 | It named an orchestration library besides mg_core, but orchestration and mgl are modules of mg_core (src/CMakeLists.txt:12) | Fixed: link mg_core only |
| C1 | Underspecification | LOW | plan Design 1 | The LoadFn returned only the song, but the override and effective-value rules need the arrangement cells | LoadFn now returns the song and its cells |

## Coverage

| Requirement | Tasks |
|---|---|
| FR-001 | T002, T008 |
| FR-002 | T006, T007 |
| FR-003 | T004, T005 |
| FR-004 | T004, T005 |
| FR-005 | T002, T008, T009 |
| FR-006 | T002, T005 |
| FR-007 | T009, T010 |
| SC-001 | T005, T007, T009 |
| SC-002 | T007 |
| SC-003 | T009 |

All 12 source asks have a named case: ac01..ac12, where ac08 and ac12 share one case.

## Constitution and result

- No constitution conflict. The core is Qt-free, the command writes nothing, and there is no provider.
- 0 critical, 1 high, 1 medium and 1 low. All three are fixed.
