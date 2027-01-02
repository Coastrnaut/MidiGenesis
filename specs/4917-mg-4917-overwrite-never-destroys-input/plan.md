# Implementation Plan: --overwrite never destroys what is being read

**Branch**: `feat/mg-4917-overwrite-never-destroys-input` | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

## Summary

One check in the part that all studio commands share compares an output with everything the command reads. The shared writer asks it for every file; a command with
several outputs, or with a long or paid step before the write, asks it earlier. The three commands with fixed file names compare the content of what is there first.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: `outputClash`, `writeFilesTogether` of MG-4755 and MG-4759 (`include/midigenesis/core/output_files.h`)

**Storage**: files the person names

**Testing**: CTest with the real binary: `cli.output_never_input`, `cli.range`, `cli.audibility`, the listening script, `chart_calibrate`; `studio_core_check` for the rule

**Target Platform**: Windows x64 (record), Linux x64, macOS arm64

**Project Type**: command line on a Qt-free core

**Performance Goals**: the comparison runs only for an output that already exists

**Constraints**: a run that replaces no input gives the same bytes, output and exit code

**Scale/Scope**: one new check, 12 command files

## Constitution Check

- Atomic, validated writes: strengthened; every refusal comes before the first write. Pass.
- No resend, no spending: the refusal comes before a send, and says that nothing was sent. Pass.
- Qt-free core, no network. Pass.
- Tests with planted faults. Pass.

Checked again after the design: no change.

## Design

1. `src/cli/studio/studio_core.cpp` `Invocation::keepInputs(outputs)`: collects the song, every option and word that names an existing file, and `alsoReads`; an option's
   own output is not an input. `checkOutputPlace` asks it, so every `writeOutput` does.
2. `alsoReads` (`src/cli/studio/studio_core.h`): the request file; the script and transcript (`studio_script.cpp`); the files of a list (`studio_metrics_batch.cpp`,
   `studio_range.cpp`, `studio_chart.cpp`, `studio_audibility.cpp`).
3. Asked before the first of several outputs, or before a long or paid step: `studio_lab.cpp`, `studio_song.cpp`, `studio_corpus.cpp`, `studio_validity_sets.cpp`,
   `studio_critique_s5a.cpp`, `studio_album_export.cpp`, `studio_chart.cpp`, `studio_metrics_batch.cpp`.
4. `studio_listen_sheet.cpp`: equal files are skipped; others are refused, also with `--overwrite` (MG-5012); `writeFilesTogether` writes both.
5. `studio_audibility.cpp`: one pass over all job files before the first write.
6. `studio_range.cpp`: one pass over all variants before the first write.

## New wording for the owner

| Where | Text |
|---|---|
| any studio command, exit 2 | `the output is the song: song.mid; choose another name` |
| the same, an option | `the output is the --list file: list.txt; choose another name` |
| the same, a file of a list or a script | `the output is a file that this command reads: song.mid; choose another name` |
| `song create`, exit 2 | the same with `; nothing was saved or sent` |
| `critique` (paid run), exit 2 | the same with `; nothing was sent` |
| `listen unblind`, exit 7 | `results.csv in the key folder already holds a different result; nothing was written. To keep this result as well, run again with --save-as NAME (it writes results-NAME.csv and counts-NAME.json).` (MG-5012) |
| `listen unblind --overwrite`, exit 2 | refused (`listen.usage`): `listen unblind never replaces a result, so --overwrite is refused here; nothing was read. To keep a second result, run with --save-as NAME (it writes results-NAME.csv and counts-NAME.json).` (MG-5012) |
| `audibility plan`, warning | `studio.audibility.kept: the earlier plan.json was kept as plan-earlier-1.json` |
| `audibility plan`, exit 7 | `a file that this command did not write has the name of a job file: PATH; nothing was written; move it away or choose another --root` |
| `range variants`, exit 7 | `a file with other content has the name of a variant and was not changed: PATH; nothing was written; pass --overwrite to replace it` |
| `range variants --overwrite`, help | `replace an existing variants.tsv, and variant files with other content` |

## Project Structure

```text
src/cli/studio/studio_core.h  src/cli/studio/studio_core.cpp  src/cli/studio/studio_script.cpp
src/cli/studio/studio_{metrics_batch,range,chart,audibility,listen,listen_sheet}.cpp
src/cli/studio/studio_{lab,song,corpus,validity_sets,critique_s5a,album_export}.cpp
tests/cli/{output_never_input,range_cli,audibility,chart_calibrate}.cmake
tests/cli/studio/listen/listen_cli.cmake  tests/cli/studio/core/studio_core_check.cpp
docs/cli/README.md  tests/resources/generated/reference/cli/command-catalog.md
```

## Complexity Tracking

None.
