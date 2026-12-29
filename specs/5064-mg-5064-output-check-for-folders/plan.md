# Implementation Plan: The two commands that write folders keep the output rules

**Branch**: `feat/mg-5064-output-check-everywhere` (MG-5064, on MG-4917 at 31ff0d6e31) | **Date**: 2026-12-26 | **Spec**: [spec.md](spec.md)

**Input**: `specs/5064-mg-5064-output-check-for-folders/spec.md`

## Summary

Both commands name the files they read under `--list` or `--root` to MG-4917's shared check, ask it for every existing file with other content
before the first write, and replace such a file atomically. `range variants` writes its table through the shared writer, which brings the project
rule, and writes nothing in a dry run.

## Technical Context

**Language/Version**: C++20 (MSVC of record; GCC and Clang in CI)

**Primary Dependencies**: the studio command core (Qt-free)

**Storage**: files named by the person

**Testing**: CTest `cli.range`, `cli.output_never_input`, `cli.r7_theory_fixtures`, `cli.r7_theory_fixtures_generate`, `backlog.cap_0563.ac01_album_cue_sheet_and_transition_preview`

**Target Platform**: Windows x64 (record), Linux and macOS (development CI)

**Project Type**: command line

**Performance Goals**: each file is flushed (MG-4760); a set of 5,000 files or more leaves out the look for stopped saves

**Constraints**: contents, names, hashes and exit codes of successful runs stay; no new wording

**Scale/Scope**: two source files, four test scripts

## Constitution Check

| Principle | Check | Result |
|---|---|---|
| I Native toolchains | C++ and CMake only | pass |
| II Deterministic core | contents of the sets are not touched | pass |
| III Optional integrations | no provider, no network | pass |
| IV Verified MIDI correctness | variant bytes unchanged | pass |
| V Proportionate verification | cases in existing scripts, five plants | pass |
| VI Honest quality | the false "nothing was written" becomes true | pass |
| VII Provenance | not touched | pass |

Post-design check: unchanged, pass.

## Design

| FR | Where | Change |
|---|---|---|
| FR-001, 002, 005 | `src/cli/studio/studio_theory_fixtures.cpp`, `writeFiles` | reads each existing target first: same content is left alone, other content is asked of `keepInputs`; only then the first write; replacing goes through `writeTextAtomic` |
| FR-001 | same, `readV2Inputs`, `readV1Tree` | each file read under `--root` is added to the files that the command reads |
| FR-002 | same, `cmdWriteManifest` | `manifest.json` is part of the one checked set, written last |
| FR-003 | `src/cli/studio/studio_range.cpp`, `cmdVariants` | no folder and no variant in a dry run; 0 written |
| FR-004 | same | the table is checked with `checkOutputPlace` before, and written with `writeOutput` |

## Project Structure

```text
src/cli/studio/{studio_range.cpp,studio_theory_fixtures.cpp}
tests/cli/{range_cli.cmake,output_never_input.cmake,studio/album_cues/album_cues.cmake}
tests/theory/fixtures/theory_fixtures_check_cli.cmake
```

**Structure Decision**: no new file.

## Plants

| Plant | Turns red |
|---|---|
| `dry-run-writes`: `range variants` ignores the dry run | `cli.range` |
| `fixtures-unasked`: the fixtures don't ask the shared check | `cli.output_never_input` |
| `check-after-first-write`: the check moves into the write loop | `cli.output_never_input` |
| `manifest-unnamed`: the manifest is not named as read | `cli.r7_theory_fixtures` |
| `project-not-asked`: the table is only checked against the inputs | `backlog.cap_0563.ac01_album_cue_sheet_and_transition_preview` (it has a project) |

Without a plant: the files that version 2 reads under --root. The set is written to `fixtures-v2/` below `--out`, and none of the files read lies in a folder
of that name, so only a link could join the two; the line that names them to the check is a second guard.
Also without a plant: an interrupted replacement (FR-005). It goes through the shared atomic writer, whose own tests stop it at each step; a stop at
the right moment can't be planted from the command line. Links and other spellings (edge case) are tested for the shared check in
`cli.output_never_input`.

## Golden files

None. No pinned hash, song or state changes.

## Complexity Tracking

None.
