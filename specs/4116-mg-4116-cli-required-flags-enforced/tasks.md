# Tasks: Claude Code is not used when its help lacks a flag we need (MG-4116)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/refusal.md
**Tests**: requested (tests first). Every test uses the planted stand-in `fake_claude_cli`; `claude` and live providers are never run.
**Build**: no build in this round of writing; build and run tasks (T019-T021) go through the lead.

## Phase 1: Setup

- [ ] T001 Add the `FAKE_CLAUDE_HELP=no_flag:<name>` mode (the listing leaves out that one flag) to helpText() in tests/tools/fake_claude_cli.cpp, and document it in the comment above it beside the existing modes

## Phase 2: Foundational (core, Qt-free)

- [ ] T002 Add `helpRead` (bool) and `missingRequired` (names of absent required flags, table order) to CliOptionalSupport, declare `kCliToolOnlyFlags` (`--mcp-config`, `--allowedTools`) and `std::optional<ProviderFailure> cliFlagsRefusal(const CliOptionalSupport&, bool usesTools)` in include/midigenesis/ai/claude_cli.h
- [ ] T003 Fill `helpRead` and `missingRequired` in cliOptionalSupport() in src/ai/provider/claude_cli_args.cpp
- [ ] T004 Implement cliFlagsRefusal in src/ai/provider/claude_cli_flags.cpp: help not read gives `cli.flags_missing` "Claude Code's --help could not be read (<reason>), so its flags are unknown; nothing was sent"; otherwise the missing required flags (tool-only ones left out when usesTools is false) named in table order: "Claude Code's --help does not list <flag>[, <flag>...], which this call needs; nothing was sent" (contracts/refusal.md)

## Phase 3: User Story 1 - A Claude Code without a required flag is refused before anything starts (P1)

**Independent test**: with the stand-in lacking `--no-session-persistence`, the studio and the factory start 0 calls and name the flag; with `FAKE_CLAUDE_HELP=fail`, 0 calls start and the message says the help could not be read.

- [ ] T005 [P] [US1] Tests of cliFlagsRefusal in tests/qt/test_claude_cli_flags.cpp: help not read; a missing every-call flag named; two missing flags in table order; a full help gives none
- [ ] T006 [P] [US1] Test of the builder's last check in tests/qt/test_claude_cli_flags.cpp: buildCliArgs with `support.helpRead` true and `--no-session-persistence` in missingRequired refuses with `cli.flags_missing`; with helpRead false it builds as today (FR-008)
- [ ] T007 [P] [US1] Studio tests in tests/qt/test_claude_cli_studio_route.cpp: `FAKE_CLAUDE_HELP=no_flag:--no-session-persistence` makes prepare() and send() refuse with `cli.flags_missing` naming the flag, with no preview and only the `--version` and `--help` starts (FAKE_CLAUDE_COUNT); `FAKE_CLAUDE_HELP=fail` gives the unreadable-help refusal
- [ ] T008 [P] [US1] Factory test in tests/cli/factory/test_factory_cli_effort.cpp: `midigenesis_ws factory` with the stand-in lacking `--no-session-persistence` exits with `cli.flags_missing` before consent and starts no send
- [ ] T009 [US1] Keep the report in probeHelp in src/qt/cli_studio_route.cpp: set support.helpRead together with the existing CliProgram::helpRead (the two always agree), support.missingRequired from checkCliHelp, and a new CliProgram::helpProblem text ("did not start", "did not end within 20 s", "ended with code N", "printed nothing") in include/midigenesis/qt/cli_studio_route.h for the unreadable message
- [ ] T010 [US1] Refuse in prepare() after the connected check and again in send() before the guard with `cliFlagsRefusal(program_->support, false)` in src/qt/cli_studio_route.cpp
- [ ] T011 [US1] Refuse after findProgram and the version check, before the effort check and before consent, in src/cli_ws/factory_host.cpp (an unreadable help now refuses every factory run, not only one naming an effort, per FR-003)
- [ ] T012 [US1] Add the builder's last check to buildCliArgs in src/ai/provider/claude_cli_args.cpp: when `inv.support.helpRead`, any flag on the built line that is in missingRequired refuses with `cli.flags_missing`

## Phase 4: User Story 2 - Tool flags are demanded only where tools are used (P2)

**Independent test**: a help lacking `--allowedTools` refuses a tool call and lets a call without tools through.

- [ ] T013 [P] [US2] Tests in tests/qt/test_claude_cli_flags.cpp: missing `--allowedTools` refuses with usesTools true and gives none with usesTools false; buildCliArgs without tools builds, with allowedTools refuses
- [ ] T014 [US2] Apply kCliToolOnlyFlags in cliFlagsRefusal (src/ai/provider/claude_cli_flags.cpp) and in the builder only for flags it actually passes (src/ai/provider/claude_cli_args.cpp)

## Phase 5: User Story 3 - mg_real_run passes no unchecked optional flag (P2)

**Independent test**: without `--cli-help`, the planned command line holds no `--max-turns` and the flag source is "no help read".

- [ ] T015 [US3] In tests/tools/real_validation.cpp: without `--cli-help`, leave `support.maxTurns` false and record the source "no help read" (replaces the line that sets maxTurns true); with it, refuse a tool cell whose help lacks a tool-only flag via cliFlagsRefusal(support, true)
- [ ] T016 [P] [US3] Test of the planned line without `--cli-help` (no `--max-turns`, source "no help read") beside the existing mg_real_run planning tests

## Phase 6: User Story 4 - The fullest command line matches the flag table (P2)

**Independent test**: the comparison passes as built and fails when a table row is removed.

- [ ] T017 [P] [US4] Test in tests/qt/test_claude_cli_flags.cpp: build the fullest line (MCP config, allowed tools, max turns, effort, all supported) and check every flag on it is a table row and every required and optional table row is on it; a planted copy of the table with one row removed must fail the same comparison

## Phase 6b: Lead ruling 2026-12-23 (unreadable help)

- [ ] T022 [US1] Read the help once more when it cannot be read; store each help read in full under the program file's SHA-256 and version (a folder the route names, test seam) and use the stored one when both reads fail, in src/qt/cli_studio_route.cpp probeHelp
- [ ] T023 [P] [US1] Tests in tests/qt/test_claude_cli_studio_route.cpp: help failing twice with no stored help refuses naming the needed flags; failing once then answering goes on; failing twice with a stored help of the same file goes on; a stored help of another file or version is not used

## Phase 7: Polish

- [ ] T018 Add one sentence on `cli.flags_missing` to docs/cli/README.md beside the existing flag-check text
- [ ] T019 Build only the touched targets through the build token (`-j 5`) via the lead
- [ ] T020 Run `^(test_claude_cli_flags|test_claude_cli_studio_route|cli\.factory_.*|tools\.real_validation.*)$`; tick code tasks only after their tests pass
- [ ] T021 Planted faults (SC-003): cliFlagsRefusal's result ignored in prepare() and in factory_host; a table row removed; record the failing test lines in the converge notes

## Dependencies

T001 before T007-T008. T002-T004 before every story. US1 first (MVP); US2-US4 after the foundation, independent of each other. T019-T021 last.

## Parallel examples

T005, T006, T007, T008 (different files or test functions); T013, T016, T017.

## Strategy

MVP is US1 (refusal in the studio and the factory). US2 narrows it for tool flags; US3 and US4 close the mg_real_run and table gaps.
