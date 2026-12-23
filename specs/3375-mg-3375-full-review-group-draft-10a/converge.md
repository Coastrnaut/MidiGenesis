# Converge: MG-3375

From reading, 2026-12-23. The code and tests passed the compiler's syntax check only. Nothing is built or run, so every task and
checklist box is open and no row below counts as passed.

| Item | Code | Test |
|---|---|---|
| FR-001, US1/AC1, SC-001 | src/analysis/chord_fit_span.cpp:53, 156 | tests/core_standalone/chord_fit_segments_check.cpp:174; tests/core_standalone/chord_fit_span_check.cpp:126 |
| US1/AC2 | src/analysis/chord_fit_span.cpp:188 | tests/core_standalone/chord_fit_span_check.cpp:140 |
| US1/AC3, FR-004, SC-003 | src/cli/studio/studio_adherence.cpp:82 | tests/core_standalone/chord_fit_segments_check.cpp:199; tests/cli/studio/adherence/r6_studio_adherence.cmake:196 and the stored goldens above it |
| FR-002, US2/AC1, SC-002 | src/analysis/chord_fit_span.cpp:150, 197 | tests/core_standalone/chord_fit_segments_check.cpp:215, 192; tests/core_standalone/chord_fit_span_check.cpp:165 |
| US2/AC2 | src/analysis/chord_fit_span.cpp:150 | tests/core_standalone/chord_fit_span_check.cpp:165 |
| FR-003, SC-004 | src/analysis/chord_fit_span.cpp:119 (one walk behind both) | tests/core_standalone/chord_fit_span_check.cpp:108 |
| FR-005 | src/mcp/tools/evaluation_tools.cpp:734, 759 | tests/core_standalone/chord_fit_segments_check.cpp:229; tests/core_standalone/r6_evaluate_adherence_check.cpp:77 |
| FR-006 | no metric row in the change | read: no registry file is touched |
| Edge: written again, no length, drums | src/analysis/chord_fit_span.cpp:58, 50 | tests/core_standalone/chord_fit_span_check.cpp:146, 154 |
| Edge: no chord map | src/analysis/chord_fit_span.cpp:170 | tests/core_standalone/chord_fit_span_check.cpp:205 |
| Public page | docs/cli/README.md:4492 | reading |

## Open

- The build, the tests, each planted fault once, the regenerated command and tool catalogs.
- A view of the segments in the studio window is a split, not part of this feature.
