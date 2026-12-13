# Implementation Plan: Back up, archive and restore a song from the command line

**Branch**: `feat/b1000-commands` | **Date**: 2026-12-13 | **Spec**: [spec.md](spec.md)

## Summary

Three thin commands over the backup, archive and restore functions that the Studio uses.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: none new

**Storage**: the files named in the contract

**Testing**: CTest: `backlog.cap_0232.ac01_ws_cli_backup_restore_as_new`, a method of `test_ws_cli` for the advice text; written and compiled, not run in this build phase

**Target Platform**: all; Windows x64 is the record platform

**Project Type**: desktop application with command lines

**Performance Goals**: none

**Constraints**: versions of the original unchanged; nothing left behind after a refusal; Qt-free core; no network

**Scale/Scope**: the files below

## Constitution Check

- I (native toolchains, Qt-free core): core code uses no Qt. Pass.
- II (offline, deterministic): no network; the same input gives the same notes. Pass.
- III, IV (modules, MIDI correctness): existing modules are extended. Pass.
- V (test first): each test has a planted or refused case; running them is left to the final test run. Pass.
- VI (honest results): what is not done is named in the spec. Pass.
- VII (privacy, provenance): nothing new is sent or collected. Pass.

Re-checked after design: no violation.

## Project Structure

```text
src/cli_ws/ws_cli.cpp                       # backup, restore, export of an archive, advice text
tests/workspace_qt/test_ws_cli_backup.cpp   # the named test
tests/workspace_qt/test_ws_cli.cpp          # advice text
docs/cli/README.md, docs/lab/reference/guides/workspace-cli.md
tests/cli/studio/audit/coverage-map.json and the generated action list
```

## Complexity Tracking

No violation.
