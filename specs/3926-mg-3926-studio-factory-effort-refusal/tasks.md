# Tasks: The studio's factory views refuse an effort the CLI cannot take (MG-3926)

**Input**: spec.md, plan.md, data-model.md, contracts/effort-refusal.md, quickstart.md

## Phase 1: Foundational

- [ ] T001 Add `factoryEffortRefusal(program, effort)` returning `factory.cli_effort_unavailable` with "the arm names effort E but Claude Code's <why>; nothing was sent" (why: "--help could not be read", "--help does not list --effort", "--help does not list that level"; empty effort never refuses) in include/midigenesis/qt/factory_cli_route.h and src/qt/factory_cli_route.cpp
- [ ] T002 Replace the inline MG-3915 checks with the shared function, same words, in src/cli_ws/factory_host.cpp

## Phase 2: User Story 1 - The studio refuses as the factory does (P1)

**Independent test**: test_factory_ask `effortRefusedInBothViews`.

- [ ] T003 [P] [US1] Refuse before building the route facts in the ask view's route resolver, src/gui/factory_ask_view.cpp
- [ ] T004 [P] [US1] Refuse before building the route facts in `factoryPanelRoutes` and declare it in src/gui/studio_shell.cpp and src/gui/studio_shell.h
- [ ] T005 [US1] Add slot `effortRefusedInBothViews` (5 cases, both views, message equal to the shared function's, 0 attempts written, fake Claude Code only) in tests/gui/test_factory_ask.cpp

## Phase 3: Polish

- [ ] T006 Build mg_qt_tests, midigenesis_ws, mg_studio_tests and midigenesis_studio through the build token (-j 5)
- [ ] T007 Run test_factory_ask, cli.factory_cli_effort and the cli.factory_* and test_factory_* suites through the test token; all pass
- [ ] T008 Run /speckit-converge against spec.md and record the result in this file

## Dependencies

T001 before T002-T004; T005 needs T003-T004; T006 needs T001-T005; T007 needs T006; T008 needs T007. T001-T005 are in the
WIP commit and are ticked only after T007 passes.
