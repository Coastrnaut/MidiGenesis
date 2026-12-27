# Tasks: The studio's factory views refuse an effort the CLI cannot take (MG-3926)

**Input**: spec.md, plan.md, data-model.md, contracts/effort-refusal.md, quickstart.md

## Phase 1: Foundational

- [X] T001 (met in the joint branch by MG-4116's `factoryProgramRefusal`, include/midigenesis/qt/factory_cli_route.h:36, src/qt/factory_cli_route.cpp:145-163, with the same three messages; the branch's own function was left out. Ticked from the joint run of T007) Add `factoryEffortRefusal(program, effort)` returning `factory.cli_effort_unavailable` with "the arm names effort E but Claude Code's <why>; nothing was sent" (why: "--help could not be read", "--help does not list --effort", "--help does not list that level"; empty effort never refuses) in include/midigenesis/qt/factory_cli_route.h and src/qt/factory_cli_route.cpp (reader tick02, 2026-12-24: include/midigenesis/qt/factory_cli_route.h:36, src/qt/factory_cli_route.cpp:146)
- [X] T002 (met: src/cli_ws/factory_host.cpp:87 calls `makeCheckedFactoryCliRoute`; no inline copy left. Ticked from the joint run of T007) Replace the inline MG-3915 checks with the shared function, same words, in src/cli_ws/factory_host.cpp (reader tick02, 2026-12-24: src/cli_ws/factory_host.cpp:88; cli.factory_cli_effort Passed)

## Phase 2: User Story 1 - The studio refuses as the factory does (P1)

**Independent test**: test_factory_claude_check `unlistedEffortRefused` (in the joint branch; T009-T012 complete it).

- [X] T003 (met: src/gui/factory_ask_view.cpp:421, `arm` refuses before a plan, and :441 `resolve`. Ticked from the joint run of T007) [P] [US1] Refuse before building the route facts in the ask view's route resolver, src/gui/factory_ask_view.cpp (reader tick02, 2026-12-24: src/gui/factory_ask_view.cpp:442)
- [X] T004 (met: `factoryPanelRoutes`, src/gui/studio_shell.cpp:1094-1123, calls `makeCheckedFactoryCliRoute`; no declaration in studio_shell.h was needed. Ticked from the joint run of T007) [P] [US1] Refuse before building the route facts in `factoryPanelRoutes` and declare it in src/gui/studio_shell.cpp and src/gui/studio_shell.h (reader tick02, 2026-12-24: src/gui/studio_shell.cpp:1164)
- [X] T005 (replaced in the joint branch: `effortRefusedInBothViews` was left out; tests/gui/test_factory_claude_check.cpp `unlistedEffortRefused` (:206-219) covers 1 of the 5 cases ("level not listed") in the Run page and the Ask view's `arm()`, code and 0 attempts; the rest is T009-T012. Ticked from the joint run of T007) [US1] Add slot `effortRefusedInBothViews` (5 cases, both views, message equal to the shared function's, 0 attempts written, fake Claude Code only) in tests/gui/test_factory_ask.cpp (reader tick02, 2026-12-24: test_factory_claude_check Passed, unlistedEffortRefused 4 rows)

## Phase 3: Polish

- [X] T006 Build mg_qt_tests, midigenesis_ws, mg_studio_tests and midigenesis_studio through the build token (-j 5) (reader tick02, 2026-12-24: gate 2 build-release; test_factory_ask, test_factory_claude_check Passed in .autonomy/evidence/MG-1807/20261224T082002Z/test-product.log)
- [X] T007 Run test_factory_claude_check, test_factory_ask, cli.factory_cli_effort and the cli.factory_* and test_factory_* suites through the test token; all pass (reader tick02, 2026-12-24: gate 2, all 26 cli.factory_* and 3 test_factory_* Passed)
- [X] T008 Run /speckit-converge against spec.md and record the result in converge.md (reader tick02, 2026-12-24: specs/3926-mg-3926-studio-factory-effort-refusal/converge.md, converged)
- [X] T009 [US1] Test (small-tests list): in tests/gui/test_factory_claude_check.cpp, the arm names effort `max` and the help is unread (`FAKE_CLAUDE_HELP=fail`, and `empty`) or has no `--effort` flag (`no_effort`): the Run page's Start and the Ask view's `arm()` and `resolve` refuse with `factory.cli_effort_unavailable` (not `cli.flags_missing`) and `nothingSent()` (FR-001, FR-005, SC-001) (reader tick02, 2026-12-24: test_factory_claude_check Passed, unlistedEffortRefused)
- [X] T010 [US1] Test (small-tests list): the pass cases in both views: no effort named, and a listed level (`max` with the full help): the Run page's route is made (its resolver gives a route) and the Ask view's `arm()` passes carrying the effort and its `resolve` gives a route; nothing is sent by the test (FR-004, SC-002) (reader tick02, 2026-12-24: test_factory_claude_check Passed, listedOrNoEffortPasses)
- [X] T011 [US1] Test (small-tests list): in each refusal case, the message of both views equals `factoryProgramRefusal`'s message for the same program, the factory host's words (FR-002, SC-001) (reader tick02, 2026-12-24: test_factory_claude_check Passed; tests/gui/test_factory_claude_check.cpp:241-246)
- [X] T012 [US1] Test (small-tests list): "level not listed" also through the Ask view's `resolve` (`unlistedEffortRefused` checks only `arm()`) (FR-001) (reader tick02, 2026-12-24: test_factory_claude_check Passed; tests/gui/test_factory_claude_check.cpp:218, :236)

## Dependencies

T001 before T002-T004; T005 needs T003-T004; T006 needs T001-T005; T007 needs T006; T008 needs T007. T001-T005 are in the
WIP commit and are ticked only after T007 passes. T009-T012 (2026-12-23, joint branch): after T005; T007 then runs them too.
