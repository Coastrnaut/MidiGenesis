# Implementation Plan: Deleted tooling scripts stay deleted everywhere (MG-2739)

**Branch**: `feat/mg-1083-2739-python-retire` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

## Summary

Add a `[deleted-returned]` rule to `mg_repo_check no-python-tooling` (tools/repo_check/checks/no_python_tooling.cpp):
a returned-names table (name, deleting feature, successor) covering MG-869's 14 deleted scripts and
`source_register_replay.py`; `scan()` reports any listed file whose last path part equals one (case-insensitive).
Self-test gains 3 hit cases and 1 non-hit case. Trace and disposition records in the feature folder.

## Technical Context

**Language/Version**: C++20 (mg_repo_check, Qt-free) | **Dependencies**: none new | **Testing**: existing CTest
`governance.r6_no_python_tooling` and `_selftest` (names, pass patterns unchanged) | **Platform**: Windows, Linux,
macOS | **Performance**: one extra compare per listed file (negligible) | **Constraints**: allowlist unchanged; docs
rule list unchanged

## Constitution Check

Qt-free tooling, C++ first, no Python added, offline. Pass (pre and post design).

## Project Structure

```text
tools/repo_check/checks/no_python_tooling.cpp   rule + self-test
specs/2739-.../trace.md                         AC-1..AC-4 trace
specs/2739-.../disposition.md                   the two one-off scripts
```
