# Implementation Plan: A command never writes its output over a file it reads

**Branch**: `feat/mg-4754-4755-no-overwrite` | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

## Summary

`outputClash` of MG-4754 (`include/midigenesis/core/output_files.h`) compares every output of a command with every file it reads and
with its other outputs. The commands with a gap call it before their first write. The table of all commands is
[contracts/command-table.md](contracts/command-table.md).

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: `isSameFile` (include/midigenesis/core/paths.h:137), `outputClash` (MG-4754)

**Storage**: files the person names

**Testing**: CTest: one CMake script over the real `midigenesis`; the spelling cases also in the core check of MG-4754

**Target Platform**: Windows x64 (record), Linux x64, macOS arm64

**Project Type**: command line over a core library

**Performance Goals**: none new

**Constraints**: a refused command writes nothing; output bytes and messages of a successful command unchanged

**Scale/Scope**: three core commands, nine more commands with a one-line gap, one test script

## Constitution Check

- Qt-free core and no network: only file names are compared. Pass.
- Tests with planted faults: one per user story. Pass.
- Windows outputs byte-identical: only refused runs change. Pass.

## Design

1. `src/cli/mgl_cli.cpp`: a small `refuseClash(outputs, inputs)` prints `error: ` and the text and returns exit 2. `cmdCompile`,
   `cmdDecompile` and `cmdImport` call it right after their usage checks, before they read anything. `cmdRegisters` uses `isSameFile`
   and keeps its message and exit 5.
2. `src/cli/main.cpp`: the same in `cmdGenerate`, `cmdPreview`, `cmdPipeline`, `cmdOccurrences` (join) and `cmdChartMidiExport`.
3. `src/cli/envelope_cli.cpp` (pool), `src/cli/recipes_cli.cpp` (compose): the same with their own way of printing a refusal.
4. `src/cli/suggest.cpp`: `--batch` and `--score-batch` use `isSameFile`; `--score-batch --midi-dir` compares each candidate file it
   writes with the inputs.

## New wording for the owner

| Where | Text |
|---|---|
| all commands closed here | `error: --out names the plan: song.mgl; nothing was written` (option, what the input is, path) |
| two outputs that are one file | `error: --out and --project name the same file: x.mid; nothing was written` |
| `suggest --score-batch` | `a candidate MIDI in --midi-dir would overwrite an input` |

## Project Structure

```text
src/cli/mgl_cli.cpp  src/cli/main.cpp  src/cli/envelope_cli.cpp  src/cli/recipes_cli.cpp  src/cli/suggest.cpp
tests/cli/output_never_input.cmake       # new, real binary
docs/mgl/README.md  docs/cli/README.md   # existing-files paragraphs
```

## Complexity Tracking

None.
