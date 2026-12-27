# Outside converge: MG-1564

- Date: 2026-12-24
- Commit: fc642405e1 (read in the code copy at main f6810460c9; no src/ or tests/ change since)
- Batch: batch-01
- Outcome: gaps (1)

Entry (studio window): main window piano roll area (mainwindow.cpp:525 `pianoRollArea`) -> the roll's More menu
(roll_resize_bar.cpp:139 "Keep the first drag direction", :142 "List voice-leading findings") -> LayeredRollWidget
(pianoroll_raster.cpp:1265 `setKeepDragDirection`, :1855 `listVoiceFindings`, :237/:1139 finding row activated ->
:1918 `selectFinding`; cursor keys -> select.cpp:100-106 `cursorOrder`/`stepCursor`; status :960) -> core gesture.cpp:236-246.
All tests below are tier_gate and Passed in gate 2.

| Item | (a) caller from entry point | (b) gate test | (c) promise texts; checked? | Gap |
|---|---|---|---|---|
| AC-1/AC-2 (merged into CAP-0192) | — | backlog.cap_0192.ac03_roll_uses_system_contrast_palette | — | no |
| FR-001 initial-axis option, 6 px | roll_resize_bar.cpp:139 -> pianoroll_raster.cpp:1265 -> gesture.cpp:241-244 | backlog.cap_0197.ac03_drag_keeps_initial_axis (test_mg1564_axis_drag); core.pianoroll_mg1564 | "Keep the first drag direction"; the GUI test finds the action by its object name, not text | no |
| FR-002 locked notes are read-only cursor stops | cursor keys -> select.cpp:100-106 -> pianoroll_raster.cpp:960 | backlog.cap_0197.ac04_keyboard_reaches_dense_notes (test_mg1564_dense_keyboard); core.pianoroll_mg1564 | "(locked, read only)" in status and accessible text; checked (test_mg1564_dense_keyboard.cpp:57-58) | no |
| FR-003 open a finding: active track, bar shown, notes selected | finding row -> pianoroll_raster.cpp:1918 `selectFinding` | backlog.cap_0197.ac05_open_finding_in_roll (test_mg1564_open_finding) | — | no |
| FR-004 each AC has a user-path test and a planted fault | the three GUI tests above | registered and Passed | — | **yes**: the planted-fault patches are outside the repository and no run of them is on record (T012 open) |
| FR-005 guide names option, stops, finding | docs/guides/professional.md:69-70, 809, 813-815 | none (doc text; read) | the guide's wording; no docs test | no (by reading) |
| FR-006 list voice-leading findings between tracks shown | roll_resize_bar.cpp:142 -> pianoroll_raster.cpp:1855 | backlog.cap_0197.ac05_open_finding_in_roll | "List voice-leading findings"; by object name | no |
| SC-001 three tests pass, three plants caught | as above | three backlog.cap_0197.* Passed | — | gap counted under FR-004 |
| SC-002 existing selection, drag, findings tests pass | — | core.pianoroll_selection, core.pianoroll_tools.*, test_layered_roll_interact, test_layered_roll_accessibility, all Passed | changed cursor order named in the author's table below | no |
| SC-003 guide wording | professional.md as FR-005 | none (read) | — | no (by reading) |

Gaps:
1. FR-004/SC-001: planted faults (planted-1564-axis-from-whole-path, -locked-skipped, -open-without-scroll) were never
   applied and run on record. Existing open task T012 covers it; no Convergence phase appended.

Record note: every task box T001-T014 is still `[ ]` although the code and tests are in and passed in gate 2.

## Earlier converge (author's, kept)

### Converge: MG-1564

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
