# Implementation Plan: Asking for help never does anything else

**Branch**: `feat/mg-4868-4870-files-true` | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4144-mg-4144-help-works-on-every-command/spec.md`

## Summary

One small shared function answers "does this line ask for help?". Each program asks it before anything else. `midigenesis` gets one table of commands, which
the dispatcher, the general help and the help of a command read. `lifecycle` reads its options with the shared option tables. Four JSON
commands break a line that would be too long.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: `cli::parseOptions` and `cli::OptionTable` (src/cli/option_table.h), the studio registry (`studio::run`)

**Storage**: none

**Testing**: CTest: one CMake script that takes the commands from the programs' own help and catalogue; one core check of the shared function

**Target Platform**: Windows x64 (record), Linux x64, macOS arm64

**Project Type**: command lines, two stdio servers and one window program

**Performance Goals**: none; one pass over the words of the line

**Constraints**: calls without arguments, wrong calls, JSON values and `--out` files stay as they are

**Scale/Scope**: 7 programs of the product, 3 tools of the repository, about 60 commands and 200 studio commands

## Constitution Check

- II, offline and local: help touches no key, provider or network. Pass.
- III, the person decides: a run is started or cancelled only by a line that asks for it. Pass.
- V, proportionate verification: one test over the catalogue, and a plant for each fault. Pass.
- Qt-free core: the shared function is a header with standard types only. Pass.

Checked again after the design: no change.

## Design

1. `include/midigenesis/core/help_request.h` (new, header only): `takeHelp(words, from, takesValue)` removes each `--help`, and each `-h` that is no value, from
   the words and says whether there was one. `takesValue(name)` is optional.
2. `src/cli/main.cpp`: a table `commands()` with name, function and usage writer. `main` asks `takeHelp` first and prints the usage of a known command,
   before `sayPrivateParts` or any parser. The dispatcher looks the command up in the table. The general help is `usageText()` and one line for
   each command of the table that has no line there. `recipes` and `nollm` get lines of their own.
3. `src/cli/command_usage.h` (new): the usage writers of the commands with a parser of their own. Each usage function becomes a writer to a
   given stream; the old function calls it with today's stream and exit code.
4. `src/cli/lifecycle_cli.cpp`: one `OptionTable` for each verb and `parseOptions`; an error ends with exit 2.
5. `src/cli_ws/ws_cli.cpp` `run`: the same question first, for every known command; `studio::run` (`src/cli/studio/studio_core.cpp`) asks it for its own lines, after the
   check for a key on the command line. `src/cli/factory_batch_cli.cpp` needs no change.
6. `src/mcp/main.cpp`, `src/cli_ws/mcp_main.cpp`, `src/visualhost/main.cpp`, `src/gui/main.cpp`: the question at the start of `main`; the usage goes to standard output.
7. `tools/ledger/main.cpp`, `tools/evidence/cli.cpp`, `tools/repo_check/main.cpp`: the same. `mg_evidence op` and the other raw commands of `mg_evidence` keep their own
   reading, because their line can hold the line of another program.
8. `printJson` in `src/cli/json_lines.h` (new): the compact text if it has at most 4095 bytes, else the text with an indent of 1. Used by the four commands for standard output only.

## New wording for the owner

See [contracts/help.md](contracts/help.md).

## Project Structure

```text
include/midigenesis/core/help_request.h  src/cli/{command_usage,json_lines}.h        # new
src/cli/{main,lifecycle_cli,lanes_cli,memory_cli,revision_cli,recipes_cli,nollm_cli,judge_cli,listen_cli,target_cli,adherence_cli}.cpp
src/cli/{tension_rank_cli,seam_preview_cli,mgl_cli,envelope_cli,review_stdio_cli,factory_cli,factory_post_cli,chart_identity_cli}.cpp
src/cli_ws/{ws_cli,mcp_main}.cpp  src/cli/studio/studio_core.cpp  src/mcp/main.cpp  src/gui/main.cpp  src/visualhost/main.cpp
tools/{ledger/main,evidence/cli,repo_check/main}.cpp
tests/cli/help_does_nothing.cmake  tests/core_standalone/help_request_check.cpp      # new
docs/cli/README.md
```

## Complexity Tracking

None.
