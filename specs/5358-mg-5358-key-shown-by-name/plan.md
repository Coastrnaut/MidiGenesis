# Implementation Plan: The key is shown by its name, not by a number

**Branch**: `feat/mg-5358-key-shown-by-name` | **Date**: 2026-12-29 | **Spec**: [spec.md](spec.md)

## Summary

Three lines of code print `k.tonic` as a number. Each prints
`theory::spellPitchClass(k.tonic, theory::keyPrefersFlats(k.tonic, k.scale))` instead. Tests come first.

## Technical Context

**Language/Version**: C++20, CMake | **Dependencies**: none new | **Storage**: none

**Testing**: CTest; one core test program without Qt, rows for the command line

**Target Platform**: Windows x64 first, Linux and macOS the same | **Project Type**: desktop studio, command line, core

**Performance**: no effect | **Constraints**: mg_core stays free of Qt; JSON and stored bytes unchanged

**Scale/Scope**: 3 source files, 3 changed lines, 2 new includes

## Constitution Check

| Rule | Holds |
|---|---|
| mg_core without Qt and network | yes, only the theory part of the same library is used |
| Offline by default, no send, no key, no cost | yes, nothing is sent |
| Focused change, no new abstraction | yes, no new function in a public header |
| Tests with every change, before the code | yes, tasks T002 to T005 come before T006 |
| No co-author lines, no new Python | yes |

After the design: the same.

## Changes

| File | Now | Then |
|---|---|---|
| `src/workspace/three_list_diff.cpp`, `keyText` | number and scale | name and scale; includes `theory/theory.h` |
| `src/analysis/notation_correction.cpp`, opening key line | "opening key set to tonic " and number | "opening key set to " and name (the header is included already) |
| `src/cli/recipes_cli.cpp`, `cmdShow` | `x.key.tonic` | name; includes `theory/theory.h` |

No shared helper: MG-5355 plans one (`theory::keyTonicName`) for its 21 places and waits for the owner's yes. A helper here
would tie the two features together. When MG-5355 is built, these three lines can call it.

## Tests

- `tests/core_standalone/mg5358_key_by_name_check.cpp`, cases `compare` and `correct`: all 12 notes in major and minor.
  The expected 24 names are written out in the test, so the test doesn't repeat the rule that it checks. The six-sharp and
  six-flat keys (number 6 major, number 3 minor) and the other keys that MG-5353 renames are compared with the shared rule
  instead, so MG-5353 doesn't turn this test red.
- `cli.recipes_show` (its pattern holds the old number) and four new rows `cli.recipes_show_key.*` for the other recipes.
- `cli.recipes_show_json_key`: the JSON still holds the number 3.
- New rows in `tests/governance/gate_core_step/core-step-dropped-tests.tsv` for each new test.

## Risks

- A text that another test pins and that the search didn't find: only the first full run shows it.
- MG-5353 and this branch touch different files, so they merge in either order.
