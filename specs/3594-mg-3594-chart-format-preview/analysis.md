# Specification Analysis Report: MG-3594 (2026-12-14)

| ID | Category | Severity | Location | Summary | Recommendation |
|----|----------|----------|----------|---------|----------------|
| F1 | Inconsistency | LOW | spec US1 scenario 3, data-model `verdict` | US1 said "expansion: identical"; the contract field is `verdict` | Fixed in this pass: US1 now says `verdict: identical` |
| C1 | Coverage | MEDIUM | spec FR-001, tasks | "No other path formats text" is a negative rule with no own test | Accept: the change adds only the three explicit entry points (T005, T009, T010); the existing import/save/check tests stay unchanged |
| C2 | Coverage | MEDIUM | spec FR-008, tasks | No task for "both dialects read as today" | Accept: no reader file changes; `core.chart_reader` and `core.chart_expand` run in T013 |
| C3 | Coverage | MEDIUM | spec SC-001, SC-002, SC-006, task T012 | The corpus run needs the 400-song manifest outside the repository, so it is an evidence run, not a CTest case | Keep T012 as a recorded run through `studio chart format` over the manifest (no holdout path; the CLI refuses one) |
| D1 | Dependency | MEDIUM | tasks Prerequisites, T005, T010 | F1 (MG-3593) defines the diagnostic type, blocking answer and possibly the chart MCP tool file | Implementation waits for MG-3593's merge; T010 follows F1's file and role binding |
| R1 | Risk | LOW | plan decision 2 | Demotion re-proves each change alone: worst case one expansion per change | Bounded by SC-006 (under 1 s per chart, measured in T012) |

No CRITICAL or HIGH findings. Constitution: no conflict (Qt-free core, offline, no write, tests first; the project's
Release-only agent rule and fast gate apply to the build check).

## Coverage

| Requirement | Tasks |
|-------------|-------|
| FR-001 | T005, T009, T010 (entry points only) |
| FR-002 | T004 (bytes and hash unchanged), T009, T010 |
| FR-003 | T001, T007 |
| FR-004 | T006 |
| FR-005 | T007, T008 |
| FR-006 | T008 |
| FR-007 | T004, T006 |
| FR-008 | T013 (existing reader and expansion tests) |
| FR-009 | T005 |
| FR-010, FR-012 | T009, T010, T011 |
| FR-011 | T002 (mg_core, Qt-free guards) |
| SC-001, SC-002, SC-006 | T012 |
| SC-003, SC-004 | T004, T008 |
| SC-005 | T011 |

## Metrics

- Requirements: 12 FR, 6 SC; tasks: 13; coverage 100% (FR-008 through existing tests).
- Ambiguities 0, duplications 0, critical 0, high 0.
