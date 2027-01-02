# Implementation Plan: A practice run writes nothing, and an option without effect is refused

**Branch**: `feat/mg-4868-4870-files-true` | **Date**: 2026-12-26 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/5008-mg-5008-practice-run-writes-nothing/spec.md`

## Summary

One table gives every `mgl` command its own options, so that any other option is refused before a file is opened. The six `studio` commands that write by themselves
ask for the practice run like the shared writer does. The `factory` commands without a practice run refuse the option. One test runs a practice run of every command and
compares the folder before and after.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: the option reader of `mgl` (`parseArgs`), `Invocation::dryRun` of the `studio` commands

**Storage**: files of the commands only; no stored format changes

**Testing**: CTest: `cli.practice_run` (CMake script), `cli.practice_run_studio` (every example of the catalogue), and steps in `cli.range`, `cli.proof_d_record`, `cli.listen_*`

**Target Platform**: Windows x64 (record), Linux x64, macOS arm64

**Project Type**: command lines

**Performance Goals**: none

**Constraints**: options that the usage names, outputs and files of real runs stay as they are

**Scale/Scope**: 22 `mgl` commands, 216 `studio` commands, 20 `factory` commands

## Constitution Check

- II, offline and local: no provider is contacted; the test uses the mock route. Pass.
- III, the person decides: a stored approval can't come from a practice run. Pass.
- V, proportionate verification: one catalogue test and a plant for each fault. Pass.
- Qt-free core: untouched. Pass.

Checked again after the design: no change.

## Design

1. `src/cli/mgl_cli.cpp`: `verbs()` lists name, options with a value, flags and function. `runMglCommand` looks the command up and reads the line with its options. The message of an unknown
   option gets "for mgl NAME; nothing was written".
2. `src/cli/studio/{studio_listen,studio_listen_sheet,studio_metric_cards,studio_range,studio_stats_validate,studio_proof_d}.cpp`: the writes stand behind `inv.dryRun`; all checks stay in front.
   `studio proof-d record` makes its own folder, so its practice run doesn't call a missing folder a fault.
3. `src/cli/factory_batch_cli.cpp`: `--dry-run` is refused for each command but `plan`, `run` and `interleave`; one line in the help says that those write the plan.
4. Guide: `docs/cli/README.md`, `docs/mgl/README.md`.

## Order

MG-4635 (branch of the neighbour) also changes `mgl_cli.cpp`; it adds no option. MG-5012 changes `studio listen unblind` and the same test file. The second to join resolves.

## Project Structure

```text
src/cli/{mgl_cli,factory_batch_cli}.cpp
src/cli/studio/studio_{listen,listen_sheet,metric_cards,range,stats_validate,proof_d}.cpp
tests/cli/{practice_run,folder_state}.cmake                    # new
tests/cli/{range_cli,proof_d_record}.cmake  tests/cli/studio/listen/listen_cli.cmake
tests/cli/studio/catalog/{catalog_check.cpp,catalog.cmake}  tests/cli/CMakeLists.txt
docs/{cli,mgl}/README.md
```

## Complexity Tracking

None.
