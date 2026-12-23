# Tasks: Claude Code is not used when its help lacks a flag we need (MG-4116)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/refusal.md
**Tests**: requested (tests first). Every test uses the planted stand-in `fake_claude_cli`; `claude` and live providers are never run.
**Build**: no build in this round of writing; build and run tasks (T019-T021) go through the lead.

## Phase 1: Setup

- [X] T001 Add the `FAKE_CLAUDE_HELP=no_flag:<name>` mode (the listing leaves out that one flag) to helpText() in tests/tools/fake_claude_cli.cpp, and document it in the comment above it beside the existing modes

## Phase 2: Foundational (core, Qt-free)

- [X] T002 Add `helpRead` (bool) and `missingRequired` (names of absent required flags, table order) to CliOptionalSupport, declare `kCliToolOnlyFlags` (`--mcp-config`, `--allowedTools`) and `std::optional<ProviderFailure> cliFlagsRefusal(const CliOptionalSupport&, bool usesTools)` in include/midigenesis/ai/claude_cli.h
- [X] T003 Fill `helpRead` and `missingRequired` in cliOptionalSupport() in src/ai/provider/claude_cli_args.cpp
- [X] T004 Implement cliFlagsRefusal in src/ai/provider/claude_cli_flags.cpp: help not read gives `cli.flags_missing` naming every flag the call needs, since none is confirmed: "Claude Code's --help could not be read twice (<reason>) and no earlier help of this program is stored, so <flag>[, <flag>...], which this call needs, could not be confirmed; nothing was sent"; otherwise the missing required flags (tool-only ones left out when usesTools is false) named in table order: "Claude Code's --help does not list <flag>[, <flag>...], which this call needs; nothing was sent" (contracts/refusal.md)

## Phase 3: User Story 1 - A Claude Code without a required flag is refused before anything starts (P1)

**Independent test**: with the stand-in lacking `--no-session-persistence`, the studio and the factory start 0 calls and name the flag; with `FAKE_CLAUDE_HELP=fail`, 0 calls start and the message says the help could not be read.

- [X] T005 [P] [US1] Tests of cliFlagsRefusal in tests/qt/test_claude_cli_flags.cpp: help not read; a missing every-call flag named; two missing flags in table order; a full help gives none
- [X] T006 [P] [US1] Test of the builder's last check in tests/qt/test_claude_cli_flags.cpp: buildCliArgs with `support.helpRead` true and `--no-session-persistence` in missingRequired refuses with `cli.flags_missing`; without a report it refuses too, unless `helpNotAsked` is set (FR-008)
- [X] T007 [P] [US1] Studio tests in tests/qt/test_claude_cli_studio_route.cpp: `FAKE_CLAUDE_HELP=no_flag:--no-session-persistence` makes prepare() and send() refuse with `cli.flags_missing` naming the flag, with no preview and only the `--version` and `--help` starts (FAKE_CLAUDE_COUNT); `FAKE_CLAUDE_HELP=fail` gives the unreadable-help refusal
- [X] T008 [P] [US1] Factory test in tests/cli/factory/test_factory_cli_effort.cpp: `midigenesis_ws factory` with the stand-in lacking `--no-session-persistence` exits with `cli.flags_missing` before consent and starts no send
- [X] T009 [US1] Keep the report in probeHelp in src/qt/cli_studio_route.cpp: set support.helpRead together with the existing CliProgram::helpRead (the two always agree), support.missingRequired from checkCliHelp, and a new CliProgram::helpProblem text ("did not start", "did not end within 20 s", "ended with code N", "printed nothing") in include/midigenesis/qt/cli_studio_route.h for the unreadable message
- [X] T010 [US1] Refuse in prepare() after the connected check and again in send() before the guard with `cliFlagsRefusal(program_->support, false)` in src/qt/cli_studio_route.cpp
- [X] T011 [US1] Refuse after findProgram and the version check, after MG-3915's effort check (its codes and test stay) and before consent, in src/cli_ws/factory_host.cpp; the fake's help is now always read
- [X] T012 [US1] Add the builder's last check to buildCliArgs in src/ai/provider/claude_cli_args.cpp: when `inv.support.helpRead`, any flag on the built line that is in missingRequired refuses with `cli.flags_missing`

## Phase 4: User Story 2 - Tool flags are demanded only where tools are used (P2)

**Independent test**: a help lacking `--allowedTools` refuses a tool call and lets a call without tools through.

- [X] T013 [P] [US2] Tests in tests/qt/test_claude_cli_flags.cpp: missing `--allowedTools` refuses with usesTools true and gives none with usesTools false; buildCliArgs without tools builds, with allowedTools refuses
- [X] T014 [US2] Apply kCliToolOnlyFlags in cliFlagsRefusal (src/ai/provider/claude_cli_flags.cpp) and in the builder only for flags it actually passes (src/ai/provider/claude_cli_args.cpp)

## Phase 5: User Story 3 - mg_real_run passes no unchecked optional flag (P2)

**Independent test**: without `--cli-help`, the planned command line holds no `--max-turns` and the flag source is "no help read".

- [X] T015 [US3] In tests/tools/real_validation.cpp: without `--cli-help`, leave `support.maxTurns` false and record the source "no help read" (replaces the line that sets maxTurns true); with it, refuse a tool cell whose help lacks a tool-only flag via cliFlagsRefusal(support, true)
- [X] T016 [P] [US3] Test of the planned line without `--cli-help` (no `--max-turns`, source "no help read") beside the existing mg_real_run planning tests

## Phase 6: User Story 4 - The fullest command line matches the flag table (P2)

**Independent test**: the comparison passes as built and fails when a table row is removed.

- [X] T017 [P] [US4] Test in tests/qt/test_claude_cli_flags.cpp: build the fullest line (MCP config, allowed tools, max turns, effort, all supported) and check every flag on it is a table row and every required and optional table row is on it; a planted copy of the table with one row removed must fail the same comparison

## Phase 6b: Lead ruling 2026-12-23 (unreadable help)

- [X] T022 [US1] Read the help once more when it cannot be read; store each help read in full under the program file's SHA-256 and version (a folder the route names, test seam) and use the stored one when both reads fail, in src/qt/cli_studio_route.cpp probeHelp
- [X] T023 [P] [US1] Tests in tests/qt/test_claude_cli_studio_route.cpp: help failing twice with no stored help refuses naming the needed flags; failing once then answering goes on; failing twice with a stored help of the same file goes on; a stored help of another file or version is not used

## Phase 6c: Reader's faults of 2026-12-23

**Independent test**: every place that starts Claude Code refuses an unconfirmed flag before consent; a replaced program is asked again; no unconfirmed `--max-turns` is passed.

- [X] T024 [P] [US1] Tests first, in tests/gui/test_factory_claude_check.cpp (registered in tests/qt/CMakeLists.txt): the Run page and the Ask view refuse a flag that is not listed, a failing help and an empty help with `cli.flags_missing`, with no start; an effort that is not listed gives `factory.cli_effort_unavailable`; a program replaced after its check is asked again; a changed version is not sent to
- [X] T025 [P] [US1] Test first, in tests/cli/factory/test_factory_cli_route.cpp: three songs, the program replaced after the first: one start, song 2 refused with `cli.flags_missing`, the run stopped with `factory.claude_check`, song 3 untouched (FR-010)
- [X] T026 [US1] `CliOptionalSupport::programSha256` and `helpNotAsked`, `cliProgramChangedRefusal`, and the builder's refusal of a call without a report in include/midigenesis/ai/claude_cli.h, src/ai/provider/claude_cli_flags.cpp and src/ai/provider/claude_cli_args.cpp (FR-008, FR-009)
- [X] T027 [US1] `CliStudioRoute::confirmProgram` (guard, file hash, version, help, flags) used by prepare() and send() in src/qt/cli_studio_route.cpp; send() refuses a version other than the preview's with `cli.version_changed`; runClaudeCli in src/qt/claude_cli.cpp starts nothing on a report of another file (FR-009)
- [X] T028 [US1] `factoryProgramRefusal` and `makeCheckedFactoryCliRoute` in src/qt/factory_cli_route.cpp, called by src/cli_ws/factory_host.cpp, src/gui/studio_shell.cpp and src/gui/factory_ask_view.cpp, and before every song by the route's sender (FR-002, FR-010)
- [X] T029 [US1] Stop the run with `factory.claude_check` in src/ai/factory/factory_run.cpp and describe it in docs/cli/README.md (FR-010)
- [X] T030 [US1] "Find Claude Code" waits on another thread in src/gui/cli_route_settings_panel.cpp, with the test findKeepsTheWindowAlive in tests/gui/test_factory_claude_check.cpp (FR-011)
- [X] T031 [US3] `listsMaxTurns` and `listsResume` in tests/tools/cli_bridge/cli_tool_loop.{h,cpp}, set from the recorded help in tests/tools/real_validation.cpp; the runner's own turn limit; tests in tests/qt/test_cli_tool_loop.cpp and tests/qt/test_real_validation_cli.cpp (FR-005)
- [X] T032 [P] [US1] The list test everyPlaceThatStartsClaudeCodeIsKnown in tests/qt/test_claude_cli_flags.cpp (FR-012)
- [X] T033 [P] [US1] Tests in tests/qt/test_claude_cli_studio_route.cpp: a stored help of another file, a help that prints nothing or never ends, a launcher script whose version changes
- [X] T034 Planted faults as patches outside the repository (planted-4116-*.patch): the Run page without the check, the Ask view without the check, an old report kept after a file change, the check before every song left out, `--max-turns` always passed, a table row removed; save the failing test lines of each
  Plant table correction (joint run, 23 December): planted-4116-run-goes-on-after-refusal.patch (the run goes on after a refused check) is proven by cli.factory_cli_route only, which tests the person's way (song 2 refused with `cli.flags_missing`, no further song tried); core.factory_run has no case for a refused check, so it stays green under that plant and is not one of its tests.

## Phase 7: Polish

- [X] T018 Add one sentence on `cli.flags_missing` to docs/cli/README.md beside the existing flag-check text
- [X] T019 Build only the touched targets through the build token (`-j 5`) via the lead
- [X] T020 Run the tests of quickstart.md (a new configure is needed first: tests/gui/test_factory_claude_check.cpp is new); tick code tasks only after their tests pass (done: the quickstart regex matched 11 tests in C:/GIT/MidiGenesis-tmp/big-gate-1223/logs/w1-t1.log (aa95ddd63f), 10 passed; the eleventh, test_claude_cli_mg4067_reply_kept, failed there under load and passed in C:/GIT/MidiGenesis-tmp/big-gate-1223/logs/w1-t2.log (59237c219c); the gate must show them again)
- [X] T021 Planted faults (SC-003): cliFlagsRefusal's result ignored in prepare() and in factory_host; a table row removed; record the failing test lines in the converge notes

## Dependencies

T001 before T007-T008. T002-T004 before every story. US1 first (MVP); US2-US4 after the foundation, independent of each other. Phase 6c after US1 and US3: T024 and T025 first, then T026, T027, T028, T029; T031 needs T026. T019-T021 and T034 last.

## Parallel examples

T005, T006, T007, T008 (different files or test functions); T013, T016, T017.

## Strategy

MVP is US1 (refusal in the studio and the factory). US2 narrows it for tool flags; US3 and US4 close the mg_real_run and table gaps.

## Phase 8: Convergence

- [X] T035 Test in tests/qt/test_real_validation_cli.cpp that a tool loop of mg_real_run starts nothing when the program file changed since the run's start (the check stands in tests/tools/real_validation.cpp runCliLoopCell; only the single request has a test so far) per FR-009 (partial)
- [X] T036 Test in tests/cli/factory/test_factory_cli_effort.cpp that a factory run without Claude Code is not stopped by a Claude Code whose help cannot be read, and sends it nothing per FR-007 (partial)
