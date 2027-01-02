# Implementation Plan: The input is kept, and a number is read whole

**Branch**: `feat/mg-4868-4870-files-true` | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4870-mg-4870-input-kept-numbers-whole/spec.md`

## Summary

The one comparison of two file names (`isSameFile`, MG-1387) gets a third answer, "not known", and every place that refuses to write over a
file treats it as "the same". The rule for a song's own folder also asks the file system. One reader in the core library reads each option
number whole or refuses it.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: `outputClash` (include/midigenesis/core/output_files.h, MG-4755); `parseNumber` (src/cli/param_parse.cpp, MG-653)

**Storage**: none new

**Testing**: CTest: a core check with a planted "cannot tell", CMake scripts over the real `midigenesis` and `midigenesis_ws`

**Target Platform**: Windows x64 (record), Linux x64, macOS arm64

**Project Type**: command line over a core library

**Performance Goals**: none new; at most one identity question for each folder above an output

**Constraints**: results, bytes and exit codes of accepted commands unchanged; mg_core without Qt

**Scale/Scope**: 14 refusing places for files, 23 options, 2 programs

## Constitution Check

- Offline, no provider, no consent path touched. Pass.
- Qt-free core: both parts are plain C++20 in mg_core. Pass.
- No silent change of a person's input: this feature removes two. Pass.
- Tests with planted faults. Pass.

Checked again after the design: no change.

## Design

1. `include/midigenesis/core/paths.h`: `enum class SameFile { No, Yes, Unknown }`; `compareFiles(x, y, identity)` holds today's
   `isSameFile` and answers `Unknown` when a name cannot be examined, or both exist and the identity question fails, unless the full names
   are equal. `isSameFile` is `compareFiles == Yes` (unchanged for its other callers); `mayBeSameFile` is `!= No`. `identity` is a test
   switch.
2. `compareFolders(target, dir)`: the folders above `target` that exist are compared with `dir` by identity. `isInsideDir` asks it when the
   names differ; `insideDir` in `src/cli_ws/ws_cli.cpp` refuses on `Yes` and on `Unknown`.
3. `outputClash`: on `Unknown` its own sentence. The other refusing places (`mgl registers`, `mgl format`, `mgl transitions`, `sameFile` in
   main.cpp, `suggest`, `lanes`, `writeFilesTogether`, the A/B render, the arrangement alternative) call `fileClash`: empty, their own sentence,
   or "cannot tell" with a way out. `placeText` does the same for a place in a song's folder.
   `studio`: `Invocation::keepInputs` (taken over from MG-4917, e2abb403e7), asked by `checkOutputPlace` and so by every `writeOutput`, compares
   the output with the files that the options name and with `alsoReads`; code `studio.usage.output_is_input`.
   Two new names: `compareFiles` compares the names below the nearest existing folders and asks whether those folders are one.
4. `include/midigenesis/core/option_number.h`, `src/core/option_number.cpp`: `readNumber(option, text)` and
   `readWhole(option, text, lowest, highest)`. `parseNumber` moves there; `param_parse` keeps its name for its callers.
5. Every option of the spec's table calls one of the two (blanks and line ends around, `2.0` for a whole number, a plus sign and, for a number with decimals, `0x78` are read as before) and refuses with its command's own usage code. In `compose`, the numbers are read
   before the brief, the song or any file is opened. `--min-free-mb` is read once, before a command is started, so no command opens the song
   for writing first.
6. `studio lock`: `idList` answers with a refusal for a bad item.

## New wording for the owner

| Where | Text |
|---|---|
| a number | `--tempo must be a number, with a point before decimals (got '120,5')` |
| a whole number | `--seed must be a whole number from 0 to 18446744073709551615 (got '1,500')` |
| cannot tell | `cannot tell whether --out and the plan are one file: NAME; choose another name for --out; nothing was written` |
| cannot tell, a place | `cannot tell whether 'NAME' lies in the song's folder; choose another place; nothing was written` |
| studio output | `the output names --input: P.mgl; nothing was written; choose another name` |
| lanes copy | `own.json is the layout itself; choose another file` |
| max-jobs | `--max-jobs must be a whole number from 0 to 2147483647 (got '-2'); -1 runs all that remain` |
| a range | `--tempo must lie in 40..200 BPM (got '300')`, `--threshold must be in [0, 1] (got '-1')` |
| lock | `--notes must be ids: ID,ID,... (got '12x'); nothing was written` |

## Project Structure

```text
include/midigenesis/core/paths.h  include/midigenesis/core/option_number.h  src/core/option_number.cpp  src/core/output_files.cpp
src/cli/param_parse.{h,cpp}  src/cli/{main,mgl_cli,suggest,lanes_cli,judge_cli,listen_cli,lifecycle_cli,revision_cli,factory_post_cli}.cpp
src/cli/studio/studio_edit.cpp  src/cli_ws/ws_cli.cpp  src/export/ab_loudness.cpp  src/arrange/template_alternative.cpp
tests/core/util/output_files_check.cpp  tests/core/util/option_number_check.cpp   # second one new
tests/cli/output_never_input.cmake  tests/cli/song_folder_spellings.cmake  tests/cli/option_numbers.cmake  # last two new
docs/cli/README.md
```

## Complexity Tracking

None.
