# Converge: MG-2432

From reading, 2026-12-23. The code and tests passed the compiler's syntax check only. Nothing is built or run, so every task and
checklist box is open and no row below counts as passed.

| Item | Code | Test |
|---|---|---|
| FR-001, FR-002, US1/AC1 to AC3, SC-001 | no change made: the Tracks dock as it is | tests/gui/test_track_solo_compact.cpp:107, 129, 64 |
| US1/AC4 | planted-2432-solo-cut (outside the repository) | tests/gui/test_track_solo_compact.cpp:109 |
| FR-003, US2/AC1 | src/gui/pianoroll_edit.cpp:340, 381 | tests/gui/test_layered_roll_drag_kept.cpp:156, 159 |
| Edges: undo, redo, another track removed or added | src/gui/pianoroll_edit.cpp:354 | tests/gui/test_layered_roll_drag_kept.cpp:162, 166 |
| Edges: own mute, solo, name, sound | src/gui/pianoroll_edit.cpp:357 | tests/gui/test_layered_roll_drag_kept.cpp:190 |
| Edge: multi-track mode | src/gui/pianoroll_edit.cpp:354 | tests/gui/test_layered_roll_drag_kept.cpp:240 |
| Edges: lasso, drawn note, song without a scene | src/gui/pianoroll_edit.cpp:342, 381 | no test of its own; the MG-421 tests hold the ending |
| FR-004, US2/AC2, AC3, SC-002 | src/gui/pianoroll_edit.cpp:344, 351 | tests/gui/test_layered_roll_drag_kept.cpp:202, 236 |
| Folded drum rows | src/gui/pianoroll_raster.cpp:526 | tests/gui/test_layered_roll_drag_kept.cpp:261 |
| FR-005 | src/gui/pianoroll_edit.cpp:386 | tests/gui/test_layered_roll_drag_kept.cpp:182 |
| FR-006, US2/AC4, SC-003 | planted-2432-drag-always-ends (outside the repository) | tests/gui/test_layered_roll_drag_kept.cpp:156 |
| Public page | docs/guides/professional.md:784 | reading |

## Open

- The build, the tests, each planted fault once.
- Whether every Solo box is in sight at 1280x720 shows only the built studio. If the first test is red there, the prepared change prepared-2432-track-columns.patch narrows the columns.
- A change of articulation alone keeps the drag (it moves nothing on the roll); a new row in the folded drum view ends it. Both are the builder's choice.
