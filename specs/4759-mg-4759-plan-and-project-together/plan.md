# Implementation Plan: A patch or fill replaces the plan and the project together, or neither

**Branch**: `feat/mg-4754-4755-no-overwrite` | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

## Summary

`mgl patch` and `mgl fill` hand the finished plan text and project text to `writeFilesTogether` (MG-4754) and compare their names with
`outputClash` first. One shared function in the command file does both, so the two commands cannot drift apart.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: `writeFilesTogether` and `outputClash` (include/midigenesis/core/output_files.h), `projectText`
(include/midigenesis/core/project.h)

**Storage**: the plan, the project and its `.bak`

**Testing**: CTest: CMake script over the real `midigenesis`; injected failures in the core check of MG-4754

**Target Platform**: Windows x64 (record), Linux x64, macOS arm64

**Project Type**: command line over a core library

**Performance Goals**: none new

**Constraints**: bytes and receipt of a successful run unchanged; no working file left

**Scale/Scope**: five commands, one shared writer

## Constitution Check

- Atomic, validated writes (Studio 2.0 section): strengthened, since two files now change together. Pass.
- Qt-free core, no network. Pass.
- Tests with planted faults. Pass.

## Design

1. `src/cli/mgl_cli.cpp` `refusePairNames(a)`: called before anything is read. Refuses the two outputs being one file, `--out-plan`
   naming the project or patch file, and `--out-project` naming the plan or patch file.
Changed on 2026-12-29: `mgl patch` and `mgl fill` use MG-5271's `savePair`; `writePair` of step 2 was left out at the join.

2. `src/cli/mgl_cli.cpp` `writePair(a, plan text, song)`: one call of `writeFilesTogether` with the plan (no backup) and the project
   (with backup). Exit 3 with the shared message on failure.
3. `cmdPatch` and `cmdFill` call both in place of their two writes; a project replaced in place is named with its backup.
4. `cmdCompile` and `cmdImport` of `src/cli/mgl_cli.cpp` and `cmdGenerate` of `src/cli/main.cpp` build all their files first and hand
   them to `writeFilesTogether` in one call. `projectText` gets a form that takes the plan stored in the project.

## New wording for the owner

| Where | Text |
|---|---|
| exit 2 | `error: --out-plan and --out-project are the same file: X; nothing was written` |
| exit 2 | `error: --out-plan is the project: X; nothing was written` (also `the plan`, `the patch file`) |
| in place, standard error | `note: --out-project replaced the project song.mgproj; its earlier content is in song.mgproj.bak` |
| in place, standard error | `note: --out-plan replaced the plan song.mgl; no copy of its earlier content is kept` |
| exit 3, not confirmed by the disk | `error: 'song.mid' was written, but the disk didn't confirm that it is stored: REASON; all files are new (song.mid)` (compile, import, generate) |
| exit 3 | `error: cannot write 'song.mgproj': REASON; no file was changed` |
| exit 3 | `error: cannot write 'song.mgproj': REASON; new: song.mgl; as before: song.mgproj; the earlier content of song.mgl is kept in PATH` (compile, import, generate; patch and fill: contracts/pair-writing.md) |

## Project Structure

```text
src/cli/mgl_cli.cpp  src/cli/main.cpp  src/core/project.cpp
tests/cli/mgl_pair_together.cmake     # new, real binary
tests/cli/output_never_input.tsv      # rows c212 to c220: compile, generate, import
tests/core/util/output_files_check.cpp  # injected second failure and failed putting back
docs/mgl/README.md
```

## Complexity Tracking

None.
