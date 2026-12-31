# Converge: MG-4351

From reading, 2026-12-23. The code, the tests and each planted fault passed the compiler's syntax check only. Nothing is built or run, so every
task and checklist box is open and no row below counts as passed.

| Item | Code | Test |
|---|---|---|
| FR-001, SC-001 | src/core/reference_licence.cpp:98 | tests/core_standalone/plan_keeps_rights_check.cpp:185, 225 |
| FR-002 | src/workspace/envelope.cpp:260; src/orchestration/workbench.cpp:255; src/gui/mgl_editor.cpp:496; src/orchestration/session_locks.cpp:42; src/orchestration/state.cpp:608; src/orchestration/specialists/specialist_util.cpp:127; src/mgl/compiler.cpp:1556; src/orchestration/autonomy/autonomy_loop.cpp:774, 774; src/cli/studio/studio_auto.cpp:453 | tests/core_standalone/plan_keeps_rights_check.cpp:139, 164; tests/gui/test_mgl_workspace.cpp:151; tests/cli/studio/plan/plan_apply_keeps_rights.cmake |
| FR-003, SC-003 | no entry, no change (the same function) | tests/core_standalone/plan_keeps_rights_check.cpp:188, 279; the pinned hash tests |
| FR-004 | no request reads the entries | tests/gui/test_ai_song_flow.cpp:787 |
| FR-005 | src/workspace/envelope.cpp:260 | tests/core_standalone/plan_keeps_rights_check.cpp:272 |
| FR-006 | docs/guides/professional.md:161 | reading |
| SC-002 | as FR-001 | tests/core_standalone/plan_keeps_rights_check.cpp:242 |

## Open

- The build, the tests, the pinned hash tests and each planted fault once.
- The dry run of a specialist (specialist_util.cpp) has no test of its own; its result reaches the song as an accepted proposal, which has one.
