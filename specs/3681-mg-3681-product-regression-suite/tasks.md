# Tasks: MG-3681

- [x] T001 [US2] Fix `first_pass` and add `joined_reply` for joined replies in src/orchestration/factory_post.cpp (FR-003)
- [x] T002 [US2] Write specs/3657-mg-3657-factory-post/amendments/001.md for the join fix
- [x] T003 [US2] Add tests/cli/regressions.cmake with CASE join_first_pass, credit_only, short_evidence and labels, plus tests/cli/regress_cases.txt
- [x] T004 [US2] Add tests/core/test_regressions.cpp with the term_set case
- [x] T005 [US1] Register the regress.* tests in tests/cli/CMakeLists.txt and tests/core/CMakeLists.txt, with no gate-excluded label
- [x] T006 Build, then run `^regress\.` plus cli.factory_post, cli.factory_binding and mgl.chart_headroom
- [x] T007 Check SC-003: revert the fix locally, confirm regress.join_first_pass fails, then restore it

## Converge (2026-12-17)

The build and run of T006 and T007:

- `^regress\.` passes 5/5, and so do cli.factory_*, core.factory_* and chart_headroom (cli, mcp, mgl).
- SC-003: with the fix reverted, regress.join_first_pass fails with "joined reply: first_pass=ON". The fix was then
  restored.
- Unrelated: governance.r6_test_honesty flags cli.chart_edit_trace, which fails before this change too. cli.factory_cli_route
  fails because mg_qt_tests is stale in this slot (that target was not built).
- One deviation from the plan, recorded in plan.md and the case table: regress.term_set guards term-set invariance
  and the silent-lead refusal. A failing terms_equal_O cannot be planted from a chart edit.

No unbuilt work remains.

## Follow-up (2026-12-17, lead brief after the MG-3678 merge)

- [x] T008 regress.silent_140 and regress.length_141 run MG-3678's core guards (silentNew and lengthCheck, the guards
  behind `studio sound check`). The case table marks silent_140 and 141 as guarded.
- [x] T009 Route fallback: runFactory refuses a real route other than the arm's with `factory.route_mismatch`
  before any sender exists. regress.route_fallback checks this. With the refusal disabled, the test fails because
  the fallback route ran.
- [x] T010 The targeted tests pass, 37 of 37: regress.*, core and cli factory_*, and analysis.must_sound_*.
