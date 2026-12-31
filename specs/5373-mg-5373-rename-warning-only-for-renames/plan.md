# Implementation Plan: A warning about renamed parts only when a part was renamed

**Branch**: `feat/mg-5371-5375` | **Date**: 2026-12-30 | **Spec**: [spec.md](spec.md)

## Summary

A small function of the plan library compares the part names of an earlier song with those of a plan and returns the missing and the new ones. `mgl compile --base` prints one warning from it. The help and the command
guide get the second half of the sentence about the stable mode.

## Technical Context

**Language/Version**: C++20, without Qt

**Primary Dependencies**: the plan document and the song of `mg_core`

**Storage**: none

**Testing**: a CMake script that runs the real program on small plans (as MG-4160 does); the test of MG-4160 follows the new words

**Target Platform**: Windows x64, Linux x64, macOS arm64

**Project Type**: command-line tool over a library

**Performance Goals**: none; a comparison of a few names

**Constraints**: no note of any compile changes; the code `mgl.compile.part_renamed` stays

**Scale/Scope**: one new source file with its header, one place in the command, two texts

## Constitution Check

- Qt stays out of the core: the function uses strings only. Pass.
- Proportionate, honest verification: the real program is run, and the notes are compared byte by byte. Pass.
- Local first: no provider. Pass.
- After the design: the same.

## Project Structure

```text
include/midigenesis/mgl/renamed_parts.h   the rule and its sentences (also for MG-5374)
src/mgl/renamed_parts.cpp                 (found by the module's file list)
src/cli/mgl_cli.cpp                       the warning and the help
docs/mgl/README.md                        the words of the help
tests/cli/mgl/mg5373_rename_warning.cmake modes unchanged, renamed, help
tests/cli/mgl/mg4160_part_edits.cmake     the expected words
tests/mgl/CMakeLists.txt                  registration
```

## Order

Tests with their registration, then the rule, then the texts.

## Complexity Tracking

None.
