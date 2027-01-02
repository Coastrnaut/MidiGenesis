# Implementation Plan: The usage of `mgl compile` explains every option it takes

**Branch**: `feat/small-s1-music-language` | **Date**: 2027-01-01 | **Spec**: [spec.md](spec.md)

## Summary

Add explaining lines for eight options to the compile entry of the usage and of the README, and one test that reads the program's own list.

## Technical Context

**Language**: C++20 (text only), CMake script for the test | **Storage**: none | **Testing**: CTest, in the gate
**Constraints**: no change of options, exit codes, notes or files

## Constitution Check

Offline, no Qt in the core, no new tool or language: passes. No risk area, so no planted fault (decision 494).

## Files

```text
src/cli/mgl_cli.cpp                     writeMglUsage, compile entry: the new lines
docs/mgl/README.md                      the same lines in the code block
tests/cli/mgl_compile_options.cmake     new: the check and its three tried cases
tests/cli/CMakeLists.txt                registers cli.mgl_compile_options (in the gate)
```

## Design

The test runs `midigenesis mgl`, cuts the entry from `mgl compile PLAN` to `mgl inspect`, and compares it with the README's entry. It
reads the option names between `{"compile",` and `cmdCompile` in the source. For each one it looks for the whole word in the entry,
then again with the first line and all `[...]` taken out. One function returns the missing names; it is also called with a changed
list and two changed texts (spec, SC-002). No contract or data model: nothing is stored.
