# Analysis: MG-2724

| ID | Category | Severity | Location | Summary | Fix |
|----|----------|----------|----------|---------|-----|
| A1 | Inconsistency | MEDIUM | tasks.md T002, plan.md Design 3 | Said the hint check links mg_mcp "like parity_check"; parity_check links mg_core and runs the `midigenesis` and `midigenesis_mcp` executables (tests/mcp/CMakeLists.txt:167-170) | Both now say so |
| A2 | Inconsistency | MEDIUM | spec.md Edge Cases | "A pickup longer than one bar is refused"; the rule is "at least as long as bar 1" (`mgl.time.pickup_too_long`, src/mgl/timeline.cpp:202) | Reworded with the code |
| A3 | Underspecification | LOW | spec.md Edge Cases | A MIDI song without a pickup bar was said to have "realised pickup 0" (realised is the compiled plan) | Now: its downbeat is the end of its first full bar; the margin shows it |
| A4 | Coverage | LOW | tasks.md T001 | The MCP case of T005 needs mg_mcp | T001 links mg_core and mg_mcp as r6_evaluate_adherence_check does |

Checked: the compiled plan writes the pickup as score bar 0 (src/mgl/timeline.cpp:111), so `barToTick(1)` is the first
downbeat; the hint texts in T006/T007 equal src/mgl/semantic.cpp:385 and src/mgl/parser.cpp:59,65.

## Coverage

| Requirement | Tasks |
|-------------|-------|
| FR-001 | T003, T004, T005 (sounding, on_downbeat, drum_pickup, no_notes) |
| FR-002 | T004, T005 (no_pickup) |
| FR-003 | T004, T005 (failed_unchanged, baseline) |
| FR-004 | T005 (mcp) |
| FR-005 | T002, T006 |
| FR-006 | T002, T007 |
| FR-007 | T002 (`backlog.r8_451.ac02`) |
| FR-008 | T004 (schema unchanged, part after the existing ones) |
| SC-001..SC-003 | T005-T009 |

Constitution: Qt-free core, offline, no grammar, prompt, metric row or CHART change. Requirements 11, tasks 9,
coverage 100%. Open after fixes: 0. Ruling still needed: the wider reading of AC-4 (spec Assumptions).
