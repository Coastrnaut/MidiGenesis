# Converge: MG-1564

From reading, 2026-12-23. The code and tests passed the compiler's syntax check only. Nothing is built or run, so every task and
checklist box is open and no row below counts as passed.

| Item | Code | Test |
|---|---|---|
| AC-1, AC-2 | met by CAP-0192 | backlog.cap_0192.ac03_roll_uses_system_contrast_palette (cited) |
| FR-001, US1/AC1, AC2 | src/pianoroll/gesture.cpp:241; src/gui/roll_resize_bar.cpp:139 | tests/gui/test_mg1564_axis_drag.cpp:63, 67, 69; tests/core_standalone/pianoroll_mg1564_check.cpp:99 |
| US1/AC3 | src/pianoroll/gesture.cpp:242 | tests/gui/test_mg1564_axis_drag.cpp:56, 73 |
| US1/AC4 | planted-1564-axis-from-whole-path | tests/gui/test_mg1564_axis_drag.cpp:63; tests/core_standalone/pianoroll_mg1564_check.cpp:111 |
| Edge: under 6 px | src/pianoroll/gesture.cpp:241 | no test of its own |
| FR-002, US2/AC1 | src/pianoroll/select.cpp:100, 105; src/pianoroll/gesture.cpp:425 | tests/gui/test_mg1564_dense_keyboard.cpp:71; tests/core_standalone/pianoroll_mg1564_check.cpp:39 |
| US2/AC2, AC3 | src/gui/pianoroll_raster.cpp:952, 1968 | tests/gui/test_mg1564_dense_keyboard.cpp:67, 80 |
| US2/AC4 | planted-1564-locked-skipped | tests/gui/test_mg1564_dense_keyboard.cpp:71 |
| Edge: every note locked | src/pianoroll/select.cpp:105 | tests/core_standalone/pianoroll_mg1564_check.cpp:77 |
| FR-003, US3/AC1 | src/gui/pianoroll_raster.cpp:1942, 1897 | tests/gui/test_mg1564_open_finding.cpp:83, 93 |
| US3/AC2 (track cannot be edited) | src/gui/pianoroll_raster.cpp:1936 | tests/gui/test_mg1564_open_finding.cpp:102 |
| US3/AC3 (other note elsewhere) | src/gui/pianoroll_raster.cpp:1953 | tests/gui/test_mg1564_open_finding.cpp:90; tests/gui/test_layered_roll_interact.cpp:116 |
| US3/AC4 | planted-1564-open-without-scroll | tests/gui/test_mg1564_open_finding.cpp:83 |
| Edge: the first note locked | src/gui/pianoroll_raster.cpp:1950 | tests/gui/test_mg1564_open_finding.cpp:112 |
| Edge: the first note's whole track locked | src/gui/pianoroll_raster.cpp:1951 | no test of its own |
| FR-004 | three patch files outside the repository | the rows above |
| FR-005 | docs/guides/professional.md:69, 781, 794 | reading |
| FR-006 | src/gui/pianoroll_raster.cpp:1851; src/gui/roll_resize_bar.cpp:142 | tests/gui/test_mg1564_open_finding.cpp:55, 127 |
| SC-002, changed order | src/pianoroll/select.cpp:100 | tests/core_standalone/pianoroll_selection_check.cpp:224; tests/gui/test_layered_roll_accessibility.cpp:351 |

## Open

- The build, the tests, each planted fault once, the regenerated list of studio actions if the two new menu entries belong in it.
- The locked stops change the cursor order of MG-419, and the refusal of a finding with one note out of the edit scope (MG-1565) is gone. Both tests say so.
- The Finding audition panel opens a place without selecting notes (MG-4127 asserts that); it is unchanged.
