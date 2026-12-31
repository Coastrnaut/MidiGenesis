# Tasks: Each song of a batch asks the usage hold again right before its start (MG-4462)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/hold-before-start.md, quickstart.md
**Tests**: required; each red test is seen failing on today's code first.

## Phase 1: Setup

- [X] T001 (log: MidiGenesis-tmp/t1-build-logs/4462-t2.log, passed) Register `cli.factory_hold_before_start` in tests/cli/CMakeLists.txt beside `cli.factory_auto_usage` (links mg_core and Qt6::Core to write the usage state)

## Phase 2: Foundational

- [ ] T002 Make the body of `CliStudioRoute::storedUsageHold` (src/qt/cli_studio_route.cpp:1060-1092) a shared free function over a usage folder and login key, declared in include/midigenesis/qt/cli_studio_route.h; the member calls it; existing studio-route tests unchanged
  Answer (from C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, list E, read at cd0451833d; box left open for a re-read): Done without a free function: `CliStudioRoute::storedUsageHold` stays the one reader, and every route asks it.

## Phase 3: User Story 1 - A hold set during a batch stops the next song (P1)

- [X] T003 [US1] (logs: red on today's code 4462-red-test.log, green 4462-t2.log; red with planted-4462-today, -no-cli-hold, -no-earlier-check, spec-handover/4462-plants-run-2026-12-24/; the --jobs 2 case is not in the test) Red test tests/cli/factory/test_factory_hold_before_start.cpp over `midigenesis_ws factory run --auto-usage --fake-claude` with 3 cells: an extra-usage mark written after cell 1 gives 1 fake start, a stop with `cli.usage.extra_usage` and the hold's end time; NOT case without mark: 3 starts; kill and rerun: still 1 start; a credential canary beside the usage state is never opened (FR-007, as the canaries of `cli.factory_auto_usage`); with `--jobs 2` each start asks the hold (Edge Cases)
- [X] T004 [US1] (logs: 4462-red-test.log red, 4462-t2.log green; red with planted-4462-before-check, -unknown-no-hold, -looks-differ, -auto-usage-only; the note is written at the fake's --version answer through a wrapper, not a held help reply) Same test: the mark written while the fake answers its help for cell 2 (held help reply) gives 1 start; an unreadable state file gives 1 start with `cli.usage.state_unreadable` and a pause (exit 4), the same at the earlier check and at the last look; extra usage stops with exit 5; typed figures instead of `--auto-usage` give the same
- [X] T005 [US1] (log: 4462-t2.log) Add `usageHold` to `FactoryCliRouteFacts` (include/midigenesis/qt/factory_cli_route.h) and ask it in `beforeStart` after the Offline check in src/qt/factory_cli_route.cpp:50-54
- [X] T006 [US1] (log: 4462-t2.log; the runner asks RunOptions::usageHold, else the route's new Route::usageHold) In src/ai/factory/factory_run.cpp change the gate's condition (:1061) to `opt.usageHold` (also with a reader) and map a route refusal with the hold's codes through the gate's own rule (:1064: extra usage stopped, other hold codes paused); the refused song's attempt has state `refused` and the code

## Phase 4: User Story 2 - The command line and the studio ask the same hold (P1)

- [X] T007 [US2] (log: 4462-t2.log; installed in the route facts only, which the runner reads through Route::usageHold, so factory_batch_cli.cpp is unchanged) Install the shared hold in `factoryHostRoutes` (src/cli_ws/factory_host.cpp:46-89) and in `RunOptions::usageHold` (src/cli/factory_batch_cli.cpp), from the login's usage folder; no credential is read
- [X] T008 [US2] (build log 4462-b3.log; test_factory_panel passed in 4462-t2.log) Pass the same function into the route facts the studio builds (src/gui/studio_shell.cpp:1539-1542)
- [ ] T009 [US2] Red test tests/gui/test_factory_run_page_hold.cpp (`gui.factory_run_page_hold`, offscreen, through the MG-4572 runner once it lands): the Run page shows the hold and its end; 1 start; register in tests/qt/CMakeLists.txt

## Phase 5: Polish

- [X] T010 [P] (log: 4462-t2.log docs.factory_hold_before_start_text passed; the sentence is at README.md:1032) Sentence of spec FR-008 at docs/cli/README.md:1016; `docs.factory_hold_before_start_text` (new, CI docs) checks it; it names `cli.factory_hold_before_start` in the promise list (A8)
- [X] T011 (log: t1-build-logs/final-targeted.log cli.factory_hold_before_start, cli.factory_cli_route, test_claude_cli_studio_route, test_claude_cli_usage_reader, test_factory_panel passed; reset-wait4.log core.factory_run passed; auto-usage3.log cli.factory_auto_usage passed) Run the targeted tests and `cli.factory_auto_usage`, `cli.factory_cli_route`, `core.factory_run`, the studio-route usage tests (unchanged without a hold, FR-006)

## Dependencies

T001-T002 first; red tests T003-T004 before T005-T006; US2 after T005.

## Implementation strategy

MVP: US1 on the command line. US2 brings the studio onto the same reader. Lands with part F on one gate; MG-4321 can reuse T002.

## Phase 6: Convergence

- [x] T012 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d: factory_cli_route.cpp:61-67; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: cli.factory_hold_before_start no. 4431 Passed) Ask the login usage hold for every song right before Claude Code starts, after its program check, with --auto-usage and typed figures alike (factory_run.cpp:1100 asks it only for typed figures today), keeping the earlier check and its stop/pause mapping, per FR-001, FR-002, FR-003, FR-007 (missing)
- [x] T013 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d: factory_host.cpp:112-114, studio_shell.cpp:1187, factory_ask_view.cpp:612) Install one shared hold function in factory run, rerun and interleave on the command line (factory_host.cpp, factory_batch_cli.cpp) and in the studio Run page route facts (studio_shell.cpp), per FR-004, SC-003 (missing)
- [ ] T014 Register cli.factory_hold_before_start (mark after cell 1, mark during the program check, unreadable state) and gui.factory_run_page_hold, per SC-001, SC-002, SC-003 (missing)
- [ ] T015 Update the sentence at docs/cli/README.md:1016 and add docs.factory_hold_before_start_text, per FR-008 (missing)

## Gate 4c review (2026-12-25)

- T001-T011 stay open: not implemented; converge (2026-12-25) appended T012-T015.
