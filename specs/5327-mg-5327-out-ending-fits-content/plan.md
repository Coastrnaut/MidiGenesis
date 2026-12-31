# Implementation Plan: MIDI is never written over a project, plan or chart

**Branch**: `feat/mg-5326-5327-no-silent-loss` | **Date**: 2026-12-29 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/5327-mg-5327-out-ending-fits-content/spec.md`

## Summary

One function in the core judges a name that is about to get MIDI: by its ending, and by the first bytes of an existing file. The 13 commands ask it before they do
anything, right after the comparison with the files they read (MG-4755). A refusal ends with exit 2.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: `NamedFile`, `outputClash` (include/midigenesis/core/output_files.h, MG-4755), `asciiLower` (core/text.h)

**Storage**: files the person names; at most 512 bytes of one file are read

**Testing**: CTest: `cli.midi_over_song` (new, the real `midigenesis`), a new case in `core.output_files`

**Target Platform**: Windows x64 (record), Linux x64, macOS arm64

**Project Type**: command line over a core library

**Performance Goals**: none new

**Constraints**: a refused command writes nothing; bytes, messages and exit codes of every other run unchanged

**Scale/Scope**: 13 commands, four source files

## Constitution Check

- Qt-free core and no network: a name and 512 bytes of a file are read. Pass.
- Tests with planted faults: one per success criterion (spec.md SC-001, SC-002). Pass. The plants wait for the owner's yes like all others.
- Windows outputs byte-identical: only refused runs change. Pass.
- New words for a person wait for the owner's yes (closeout/words-g17.md). Pass.

Checked again after the design: unchanged.

## Design

1. `include/midigenesis/core/output_files.h`, `src/core/output_files.cpp`: `midiOverSong(out, projectWay)` returns the reason to refuse or an empty text. First the
   ending (`.mgproj`, `.mgl`, `.mgchart`, any case), then the content of an existing regular file: it begins with `{` and its first line names the format
   `midigenesis.project` within its first 512 bytes (`projectTextWith` in src/core/project.cpp writes the hash, then the format, then everything of any length).
2. `src/cli/main.cpp`: a table beside `commandClash` with the commands and their way to save a project; asked once before the command runs, after `commandClash`.
   `generate --read-back` is left out. A name for which the command saves a project (`.mgproj`, small letters, as `isProjectPath` asks) or a chart (`kick-lock`,
   `.mgchart`) is left out.
3. `cmdExportPlanned` in the same file asks for each name it is going to write, because with several ports these aren't the name typed.
4. `cmdCompile` in `src/cli/mgl_cli.cpp` and `cmdCompose` in `src/cli/recipes_cli.cpp` ask after their `outputClash`.
5. `docs/cli/README.md`, "Existing files": one sentence.

## Project Structure

```text
specs/5327-mg-5327-out-ending-fits-content/   spec, plan, research, data-model, quickstart, contracts/refusal.md, checklists, tasks
include/midigenesis/core/output_files.h, src/core/output_files.cpp
src/cli/main.cpp, src/cli/mgl_cli.cpp, src/cli/recipes_cli.cpp
tests/core/util/output_files_check.cpp
tests/cli/midi_over_song.cmake, tests/cli/CMakeLists.txt
docs/cli/README.md
```

**Structure Decision**: beside MG-4755's comparison, which has the same callers and the same moment.

## New wording for the owner

See [contracts/refusal.md](contracts/refusal.md).

## Results

**Built and tested in gate 32**: run 20261230T231236Z at cd0451833d, C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log, sha256 a8c23d45e4.
`cli.midi_over_song` no. 4413, `cli.output_never_input` no. 4412, `core.output_files` no. 598 and `cli.mg4160.fill`, `.rest`, `.rename` and `.same` no. 5305 to 5308 Passed,
and so did every other `cli.` test of that run, the earlier tests of the 13 commands among them (SC-003).

**Not run yet**: the planted faults of SC-001 and SC-002. The run by hand of quickstart.md has no log.
