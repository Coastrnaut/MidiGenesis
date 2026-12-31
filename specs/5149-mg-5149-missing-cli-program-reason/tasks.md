# Tasks: A missing Claude Code program gives the right reason

**Input**: [spec.md](spec.md), [plan.md](plan.md)
**Tests**: required by FR-007 and the plants rule. Plants go red with their own failure, then green.
**Ticks**: a task is ticked only from its log or diff.

## Phase 1: Setup

- [ ] T001 Merge `fix/real-validation-gapless-swap` (4f544f6e9a) into this branch in one go and commit the merge; it brings `missingProgramStartsNothing` into tests/qt/test_real_validation_cli.cpp

## Phase 2: Foundational

- [ ] T002 Add `bool cliProgramMissing(const QString& program)` to src/qt/claude_cli.h and src/qt/claude_cli.cpp: true when there is no file at the path after resolving links (`!QFileInfo::exists`); a folder counts as present (Plan D2)

## Phase 3: User Story 1 + 2 - the missing-program reason, the guard unchanged (P1)

**Independent test**: under the CTest `MG_NO_LIVE_CALLS=1`, a missing path refuses with `cli.binary_unreadable`; a folder or a present non-stand-in still refuses with `provider.live_refused`.

- [ ] T003 [US1] In src/qt/cli_studio_route.cpp `CliStudioRoute::confirmProgram`, return `cli.binary_unreadable` with its existing sentence when `cliProgramMissing(prog.program)`, before `cliLiveCallRefusal`; no hash, help or version recorded; the refusal goes through the same return path that shows and logs the other program refusals (FR-001, FR-002, FR-005, FR-006)
- [ ] T004 [US1] In src/qt/claude_cli.cpp `runClaudeCli`, refuse with `cli.binary_unreadable` and its existing sentence when `cliProgramMissing(cfg.program)`, before `cliBinarySha256` (FR-001)
- [ ] T005 [US2] Add slot `missingProgramChecksBeforeGuard` in tests/qt/test_real_validation_cli.cpp. It covers a path that never existed (`cli.binary_unreadable`, nothing started), a folder path (`provider.live_refused`) and a present non-stand-in copy (`provider.live_refused`), then the stand-in put back at the missing path runs (Story 1 scenario 4), all inside the test's temp folder (FR-004, FR-007)

## Phase 4: User Story 3 - the gap test becomes a plain check (P2)

- [ ] T006 [US3] In tests/qt/test_real_validation_cli.cpp `missingProgramStartsNothing`, remove the `QEXPECT_FAIL`. Check that the refused cells carry `cli.binary_unreadable` in their logged reason (FR-006) and that no file under the run folder has the guard sentence "MG_NO_LIVE_CALLS=1 is set" (FR-007)

## Phase 5: Plants and checks (only after run-g8.sh has ended)

- [ ] T007 Write plants s1 (no early check in confirmProgram), s2 (no early check in runClaudeCli) and s3 (folder treated as missing) under C:/GIT/MidiGenesis-tmp/spec-handover/mg-5149/, with `git apply --check` in a log
- [ ] T008 Build `mg_qt_tests` with a named target and its own build token. Run `^test_real_validation_cli$` through CTest with its own test token (`-DPOOL=test`). Green log in spec-handover/mg-5149/green.log
- [ ] T009 For each of s1-s3: apply, build, restore, run the test; expect red with the plant's own failure. Then check the tree is clean and run green again. Logs in spec-handover/mg-5149/
- [ ] T010 Run the test 20 times (`--repeat until-fail:20`) for SC-003, and the targeted Qt and CLI tests of cycle-time rule 2

## Phase 6: Owner branch

- [ ] T011 Create branch `owner/mg-5149-not-found-sentence` from this branch's tip. Change only the code to `cli.program_not_found` and the sentence to the proposed owner wording in the two early checks and the two tests ("not found"); leave it for the owner (FR-002)

- T011 is replaced by the commit "MG-5149 text" on the same branch (2026-12-31, spec Clarifications).
- [ ] T012 The run of 26 Dec (spec-handover/mg-5149/final.log) was red in both tests of T005 and T006, because of the tests. T005 is now slot `missingProgramIsNotALiveCallRefusal` in tests/qt/test_claude_cli_live_guard.cpp; T006 expects the reason in the first refused cell and `real.halted` after it. Run `^(test_real_validation_cli|test_claude_cli_live_guard)$` again

## Notes

- A present but unreadable file (Story 1 scenario 3) and batch or factory cells use code this feature leaves unchanged. They get no new test here; T009's plants show that the order is the only change (analyze C3).

- Reading, 12-26 (no build yet):
  - The cell record writes the reason code as text in `failure_code` (tests/tools/real_validation.cpp:2725), so the tests read that field.
  - Two more start paths ask the live-call guard. The usage-report start in src/qt/cli_studio_route.cpp:1617 is not changed yet; FR-001 may need it, so it waits for the review. The tool-loop invoker in tests/tools/cli_bridge/cli_tool_loop.cpp:224 already skips the guard for a missing file and answers `cli.start_failed`.
  - Plant s2 may stay green: runClaudeCli already checked the unreadable file before the guard. If it does, its log shows that the early check there only keeps one order.

## Dependencies

T001 → T002 → T003, T004 → T005, T006 → T007 → T008 → T009 → T010 → T011. T003 and T004 touch different files and can be written in parallel. Builds wait until run-g8.sh is through.
