# Tasks: MG-3681

- [ ] T001 [US2] Fix `first_pass` and add `joined_reply` for joined replies in src/orchestration/factory_post.cpp (FR-003)
- [ ] T002 [US2] Write specs/3657-mg-3657-factory-post/amendments/001.md for the join fix
- [ ] T003 [US2] Add tests/cli/regressions.cmake with CASE join_first_pass, credit_only, short_evidence and labels, plus tests/cli/regress_cases.txt
- [ ] T004 [US2] Add tests/core/test_regressions.cpp with the term_set case
- [ ] T005 [US1] Register the regress.* tests in tests/cli/CMakeLists.txt and tests/core/CMakeLists.txt, with no gate-excluded label
- [ ] T006 Build, then run `^regress\.` plus cli.factory_post, cli.factory_binding and mgl.chart_headroom
- [ ] T007 Check SC-003: revert the fix locally, confirm regress.join_first_pass fails, then restore it
