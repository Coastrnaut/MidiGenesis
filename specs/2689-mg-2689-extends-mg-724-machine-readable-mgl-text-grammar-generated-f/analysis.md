# Analysis: MG-2689

| ID | Category | Severity | Location | Summary | Fix |
|----|----------|----------|----------|---------|-----|
| A1 | Inconsistency | MEDIUM | spec.md Context table | Fuzz tests named `core.mgl_grammar_fuzz*`; they register as `core.r6_${_mg726}` (tests/core/CMakeLists.txt:1103), so `core.r6_mgl_grammar_fuzz*` | Renamed |
| A2 | Ambiguity | LOW | tasks.md F5 | F5 said what would change but not which assertion must fail | F5 now names `shownInReference` and the T004 order-line case |

Checked, no finding: `test_mgl_schema` is the CTest name of tests/unit/test_mgl_schema.cpp (tests/qt/CMakeLists.txt:17-20
glob); tests/mgl/CMakeLists.txt's `CMAKE_CURRENT_SOURCE_DIR` is tests/ (served_guide_examples_check at :278), so T006's
path is right; the 14/4 split holds on the lint-clean examples (PPQ :175, PICKUP :190, PHRASE :156 are in examples that
`lintCleanReplacements` keeps or replaces with the same statement lines); docs/mgl/grammar.md:59, :60, :65, :66 hold
the four grammar lines.

## Coverage

| Requirement | Tasks |
|-------------|-------|
| FR-001 | T004 (`statementKeywords`) |
| FR-002 | T004 (`shownInReference`, `describedOnPage`) |
| FR-003 | T002, T003 |
| FR-004 | T004, T005 (F1-F3) |
| FR-005 | T004 (contract output) |
| FR-006 | T002 (comment), T003 (no text edit), T008 |
| FR-007 | T005, T007 (F1-F5) |
| SC-001 | T005 |
| SC-002 | T005 |
| SC-003 | T008 |

Constitution: Qt-free mg_core, offline, C++/CMake; no grammar, grammar revision, prompt version, metric row or CHART
change. Requirements 10, tasks 9, coverage 100%, critical 0. Open after fixes: 0.
