# Converge: MG-3380

From reading, 2026-12-23. The code and tests passed the compiler's syntax check only. Nothing is built or run, so every task and
checklist box is open and no row below counts as passed.

| Item | Code | Test |
|---|---|---|
| FR-001, US1/AC1, SC-001 | src/analysis/chord_fit_span.cpp:98 | tests/core_standalone/chord_fit_segments_check.cpp:126; tests/core_standalone/non_chord_class_check.cpp:89 |
| FR-002 suspension | src/analysis/non_chord_class.cpp:70 | tests/core_standalone/non_chord_class_check.cpp:89, 100, 107 |
| FR-002 passing, neighbour | src/analysis/non_chord_class.cpp:88, 89 | tests/core_standalone/non_chord_class_check.cpp:129 |
| FR-002 appoggiatura | src/analysis/non_chord_class.cpp:91 | tests/core_standalone/non_chord_class_check.cpp:138, 142 |
| FR-002 strong beat | src/analysis/metric_song.cpp:259 (the onset reading's rule, shared) | tests/core_standalone/non_chord_class_check.cpp:133 |
| FR-003, US1/AC2, SC-002 | src/analysis/chord_fit_span.cpp:101 | tests/core_standalone/chord_fit_segments_check.cpp:138 |
| FR-004 | src/analysis/chord_fit_span.cpp:168, 169, 210 | tests/core_standalone/chord_fit_segments_check.cpp:146, 156 |
| US1/AC3, FR-005, SC-004 | src/cli/studio/studio_adherence.cpp:82 | tests/core_standalone/chord_fit_segments_check.cpp:199; the span and segment checks of MG-3375 |
| US2/AC1, AC2, SC-003 | src/analysis/non_chord_class.cpp:80 | tests/core_standalone/non_chord_class_check.cpp:117; tests/core_standalone/chord_fit_segments_check.cpp:146 |
| FR-006 | src/mcp/tools/evaluation_tools.cpp:759 | tests/core_standalone/chord_fit_segments_check.cpp:229 |
| FR-007 | no metric row, no style rule in the change | read |
| Edges: missing neighbours, several notes at once, early next note, written again | src/analysis/non_chord_class.cpp:83, 73, 124 | tests/core_standalone/non_chord_class_check.cpp:150, 166 |
| Public page | docs/cli/README.md:4492 | reading |

## Open

- The build, the tests, each planted fault once, the regenerated command and tool catalogs.
- The strong-beat rule moved out of metric_song.cpp unchanged; core.r6_adherence_planted and the metric tests must show the same numbers.
- In a track of whole chords the note before and after is another note of the chord, so the classes say little there; the page says so.
