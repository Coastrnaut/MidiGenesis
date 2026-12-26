# Implementation Plan: A command never writes its output over a file it reads

**Branch**: `feat/mg-4754-4755-no-overwrite` | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

## Summary

`outputClash` of MG-4754 (`include/midigenesis/core/output_files.h`) compares every output of a command with every file it reads and
with its other outputs, the backup names included. `midigenesis` asks it once, from one list, before a command runs; the command
groups with their own option reader ask it themselves. The table of all commands is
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

**Scale/Scope**: every command of `midigenesis` that replaces an existing file; one test script driven by a table

## Constitution Check

- Qt-free core and no network: only file names are compared. Pass.
- Tests with planted faults: one per user story. Pass.
- Windows outputs byte-identical: only refused runs change. Pass.

## Design

1. `src/cli/mgl_cli.cpp`: a small `refuseClash(outputs, inputs)` prints `error: ` and the text and returns exit 2. `cmdCompile`,
   `cmdDecompile` and `cmdImport` call it right after their usage checks, before they read anything. `cmdCompile` leaves the pair
   `--project` and `--base` out, and says after the write which backup holds the earlier base. `cmdRegisters` uses `isSameFile`
   and keeps its message and exit 5.
2. `src/cli/main.cpp` `commandClash`: a list of commands with their output and input options, asked once before the command runs. The
   separate checks it makes unreachable are removed where they were one line of their own.
3. `src/cli/envelope_cli.cpp` (pool, write), `src/cli/recipes_cli.cpp` (compose), `src/cli/factory_post_cli.cpp` (parity): the same
   comparison with their own way of printing a refusal.
4. `src/cli/suggest.cpp`: `--batch` and `--score-batch` use `isSameFile`; `--score-batch --midi-dir` compares each candidate file it
   writes with the inputs.

## New wording for the owner

| Where | Text |
|---|---|
| all commands closed here | `error: --out names the plan: song.mgl; nothing was written` (option, what the input is, path) |
| two outputs that are one file | `error: --out and --project name the same file: x.mid; nothing was written` |
| `mgl compile --base X --project X`, standard error | `note: --project replaced the --base file X; its earlier content is in X.bak` |
| a backup that is an input | `error: the backup of --project names the --base file: X.bak; nothing was written` |
| a file of fixed name | `the report of --dir`, `the envelope.json of --dir` in place of the option |
| `suggest` | `suggest: --out names a file it reads: X; nothing was written`; `the MIDI file of candidate c1` as the name of a made file |
| `export --dir --replace` | `error: the input file X lies in the folder that --replace would remove: D/Name; nothing was written` |
| `listen package` | `error: [pref.loop.same_file] trial clip names the clip of v1: X; nothing was written` |
| `studio stats validate` | `--out, --record-out and the --record file must be different files; nothing was written`; `--out and --record-out must not replace a file of --reference-dir; nothing was written` |
| `studio theory fixtures write-manifest` | `manifest.json under --out already exists and was not changed; pass --overwrite` |

## Project Structure

```text
src/cli/mgl_cli.cpp  src/cli/main.cpp  src/cli/envelope_cli.cpp  src/cli/recipes_cli.cpp  src/cli/suggest.cpp
src/cli/factory_post_cli.cpp
tests/cli/output_never_input.cmake       # new, real binary
tests/cli/output_never_input.tsv         # its table: case of R278, exit code, message, command line
docs/mgl/README.md  docs/cli/README.md   # existing-files paragraphs
```

## Complexity Tracking

None.
