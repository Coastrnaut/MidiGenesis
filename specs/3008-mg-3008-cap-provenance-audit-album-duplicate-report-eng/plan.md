# Implementation Plan: The album duplicate alert names what it compared

**Branch**: `feat/b1000-album-checks` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

## Summary

`studio album duplicates` already reads the head of each track's branch. The command adds a `tracks` list from those same snapshots beside
the report. The command's test gets a completeness check that accepts a real alert and rejects planted incomplete ones.

## Technical Context

**Language/Version**: C++20, CMake script for the test

**Primary Dependencies**: none new

**Storage**: none; the command only reads

**Testing**: CTest `cli.r6_album_duplicates`, extended (written, not run)

**Target Platform**: all

**Project Type**: desktop application with a command line

**Performance Goals**: no extra read

**Constraints**: the report `mg.album.duplicates/1`, the guard version `mg-746/1`, its limits and the outcome names stay; recorded reports stay readable

**Scale/Scope**: one command, its published result description and one test script

## Constitution Check

- I: command code only, no Qt in the core. Pass.
- II: same project gives the same result. Pass.
- III: the comparison stays unaware of stored versions. Pass.
- IV: nothing is written. Pass.
- V: planted incomplete alerts must be rejected; running the test is left to the final test run. Pass.
- VI (honest results): a track without a song says so; limits stay provisional. Pass.
- VII: branch and version ids of the user's own project, shown only to the user. Pass.

Re-checked after design: no violation.

## Project Structure

```text
src/cli/studio/studio_album_duplicates.cpp                          # the list and its published description
tests/resources/generated/reference/cli/command-catalog.md          # generated text, updated with it
tests/r6/autonomy/album_duplicates/r6_album_duplicates.cmake        # completeness check, planted cases, edit case
tests/r6/autonomy/album_duplicates/README.md
```

**Structure Decision**: extend the existing command and its test.

## Complexity Tracking

No violation.
