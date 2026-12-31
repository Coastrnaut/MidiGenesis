# Implementation Plan: A missing Claude Code program gives the right reason

**Branch**: `feat/mg-5149-missing-cli-program-reason` | **Date**: 2026-12-26 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/5149-mg-5149-missing-cli-program-reason/spec.md`

## Summary

Put a "no file at the path" check in front of the live-call guard in both places that check the Claude Code program before a start. When there is no file, refuse with the existing true reason `cli.binary_unreadable` ("the Claude Code program file could not be read; nothing was started"), so `MG_NO_LIVE_CALLS=1` no longer hides a missing program behind `provider.live_refused`. Present files keep today's order, so the guard refuses every present non-stand-in program as before. The new `cli.program_not_found` sentence is kept for a separate owner branch (Clarifications 2026-12-26).

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets)
**Primary Dependencies**: Qt 6 (Qt layer only; `mg_core` untouched)
**Storage**: none (cell records in the run folder are unchanged in shape)
**Testing**: QtTest `test_real_validation_cli` through CTest only (`^test_real_validation_cli$`); the tool is never run by hand
**Target Platform**: Windows x64 primary; Linux and macOS build the same code
**Project Type**: desktop app plus CLI tools
**Performance Goals**: one extra file-existence check per start, no measurable cost
**Constraints**: offline default and the live-call guard unchanged for present files; no resend; owner wording for new sentences
**Scale/Scope**: 2 source files, 1 test file

## Constitution Check

- Qt-free core (Principle on `mg_core`): PASS, changes only in `src/qt`.
- Offline default / no live calls outside consent: PASS. The guard still runs for every present file. A missing file can never start, so moving the check earlier cannot allow a call.
- No silent fallback, switch or resend: PASS. A refusal stops the cell. Nothing is retried.
- Owner wording for refusal texts: PASS. Only an existing sentence is used here; the new one is on its own branch for the owner.
- Tests delete only their own temp folders: PASS (the test works in its QTemporaryDir).

## Design decisions (Phase 0)

- **D1: Where the check goes.** It goes in `CliStudioRoute::confirmProgram` (src/qt/cli_studio_route.cpp), before `cliLiveCallRefusal`, and in `runClaudeCli` (src/qt/claude_cli.cpp), before `cliBinarySha256`. The live check comes later there anyway, but the early check keeps one order in both places. Rationale: these are the only two places that check the program before a start (studio, batch and factory sends use the first; experiment lanes and real_validation use the second). Alternative considered: change `cliLiveCallRefusal` to return nothing for a missing file. Rejected: it would make the guard depend on the file check and blur its job.
- **D2: What "missing" means.** No regular file at the path after resolving links: `QFileInfo(program).isFile()` is false and `exists()` is false. A folder exists, so it is not missing; the guard still refuses it. A broken link counts as missing. One shared helper, `cliProgramMissing(const QString&)`, in claude_cli.cpp/.h.
- **D3: Reason.** Existing `cli.binary_unreadable` and its sentence (true: a file that is not there cannot be read). Owner branch: `cli.program_not_found` plus the proposed sentence, changing only these two strings.
- **D4: No state.** The route returns before hashing, so no program hash, help report or version is recorded for the missing path (FR-005).

## Interface contract (Phase 1)

The refusal a person and a cell record see:

| Situation | Guard `MG_NO_LIVE_CALLS` | Code | Sentence |
|---|---|---|---|
| no file at path | off or on | `cli.binary_unreadable` (owner branch: `cli.program_not_found`) | "the Claude Code program file could not be read; nothing was started" |
| folder at path | on | `provider.live_refused` | unchanged |
| present non-stand-in | on | `provider.live_refused` | unchanged |
| present planted stand-in | on | none, it runs | |
| present, unreadable | off | `cli.binary_unreadable` | unchanged |

## Tests and plants

- `missingProgramStartsNothing` (from fix/real-validation-gapless-swap): drop `QEXPECT_FAIL`. The cells after the removal carry `cli.binary_unreadable` and never the guard sentence "MG_NO_LIVE_CALLS=1 is set". On the owner branch the check becomes "not found".
- New slot `missingProgramChecksBeforeGuard`: under the test's `MG_NO_LIVE_CALLS=1`, a start with a path that never existed refuses with `cli.binary_unreadable`; a folder path refuses with `provider.live_refused`; a present copy of a non-stand-in program refuses with `provider.live_refused`.
- Plants (under C:/GIT/MidiGenesis-tmp/spec-handover/mg-5149/):
  - s1: remove the early check from confirmProgram. Red in both slots.
  - s2: remove it from runClaudeCli. Red in the new slot's path through the real_validation tool.
  - s3: treat a folder as missing. Red on the folder case.

## Quickstart (validation)

After run-g8.sh ends and gate 7 has logged "gate exit=":
1. Build: `cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg_qt_tests`.
2. Test: `... cmake -DPOOL=test -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^test_real_validation_cli$"`. Expect green.
3. Plants s1-s3: apply, build, restore, test, expect red; then the clean tree green. Then the targeted Qt and CLI tests (cycle-time rule 2).

## Project Structure

```text
src/qt/claude_cli.h / claude_cli.cpp   # cliProgramMissing helper; early check in runClaudeCli
src/qt/cli_studio_route.cpp            # early check in confirmProgram
tests/qt/test_real_validation_cli.cpp  # gap test made plain; new slot
```

## Complexity Tracking

None.
