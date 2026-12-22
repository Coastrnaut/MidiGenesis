# Specification Analysis Report: MG-2628

| ID | Category | Severity | Location(s) | Summary | Resolution |
|----|----------|----------|-------------|---------|------------|
| U1 | Underspecification | HIGH | spec.md FR-007, SC-002 | The CLI test cannot switch the pickup reading off (no option, FR-008), so "fails when switched off" was untestable as written. | Fixed: the planted fault runs in the core check with `readPickup` off and must give the shape the CLI test rejects. |
| A1 | Ambiguity | MEDIUM | tasks.md T003 | "source map or MIDI bytes" left the comparison method open. | Fixed: compare note lists of both MIDI files through `mgl decompile --notes --json`, plus meter and tempo lines. |
| C1 | Coverage | LOW | spec.md FR-004 | Byte-identity is proven only by the existing suites (no new task). | Accepted: T008 runs mgl.decompile, cli.mgl_decompile_overlap, cli.mgl_import, cli.mgl_plan_level_roundtrip, cli.mgl_lint_summary_mg1723 unchanged. |

## Coverage

| Requirement | Tasks |
|-------------|-------|
| FR-001, FR-002 | T005, T006 |
| FR-003 | T003, T005 |
| FR-004 | T005 (short-bar case), T008 |
| FR-005 | T006, T007 |
| FR-006 | T007 |
| FR-007 | T003, T004, T005 |
| FR-008 | T001, T009 |
| FR-009 | T002 |

Constitution: no conflict (Qt-free core, offline, verified MIDI correctness by planted fixtures).

Metrics: 9 requirements, 9 tasks, coverage 100%, ambiguities 1 (fixed), duplicates 0, critical 0.

Next: implement.
