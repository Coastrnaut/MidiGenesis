# Tasks: the chart repair loop, completed (MG-3597)

- [x] T001 [US1] Test first: `loop` case in tests/mgl/chart_patch_check.cpp (events in order, no text, open send refused, close) and CTest `core.chart_repair_loop` in tests/mgl/CMakeLists.txt
- [x] T002 [US1] Run events and the open-send scan in src/orchestration/chart_repair.cpp; `closeOpenSend` in include/midigenesis/orchestration/chart_patch.h
- [x] T003 [US2] Test first: budget cases (nothing sent; attempt 2 not sent; reserved and actual apart)
- [x] T004 [US2] Budget in RepairOptions and the loop
- [x] T005 [US3] Test first: revision cases (staged; repaired on attempt 2; rewrite refused; request refusals)
- [x] T006 [US3] Revision mode in the loop
- [x] T007 [L] Tests in the `core` case: a seed whose build puts pass 1's downbeat before the pass's first tick (still pass 1's note by its trace: the pass-1 patch stages, the pass-0 patch is out_of_scope); a direct comparison where a pass note moved into the next pass's bars is out_of_scope and a base note outside the allowance is not the pass's note
- [x] T008 [L] Per-lane pass allowance in src/orchestration/chart_patch.cpp and chart_patch_internal.h
- [x] T009 [US1-3] studio chart repair options in src/cli/studio/studio_chart.cpp, cli case tests
- [x] T010 Regenerate the CLI catalog outputs, CLI README row, test-audit row; targeted tests and agent-ninja-product
