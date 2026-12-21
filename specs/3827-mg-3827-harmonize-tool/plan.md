# Implementation Plan: Harmonize tool for AI sessions

**Branch**: `feat/g-engines-4` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

## Summary

The steps of the command `harmonize` (checks, bars, chords, locks, chord track) move into one shared function. The command calls it
and prints what it printed before. The new tool `melody.harmonize` calls it on a copy of the open song and stores the copy as a
candidate of the session.

## Technical Context

**Language/Version**: C++20, no Qt

**Primary Dependencies**: none new

**Storage**: session candidates in memory, as for the other tools; no file

**Testing**: CTest `mcp.melody_harmonize` (tool against the real command) and the existing `cli.harmonize`

**Target Platform**: Windows x64 first; Linux and macOS as they are

**Project Type**: command line and tool server

**Performance Goals**: inside the server's 10 s limit per call; the harmonizer is linear in spans

**Constraints**: the command's output and files stay byte-identical; the studio's role tool subsets stay as they are

**Scale/Scope**: one tool, one shared function, one test, one doc section, tool count 101 to 102

## Constitution Check

| Rule | Result |
|---|---|
| Qt-free core | Pass: shared function in the core, tool in the Qt-free tool library |
| Offline, no silent sends | Pass: no network, no provider text changes |
| Transactional changes, locks, approval | Pass: candidate only, revision checked, lock check before storing |
| No shell, file or network tools | Pass: ids only, no path |
| Old output unchanged | Pass: guarded by `cli.harmonize` and by the comparison in the new test |

Checked again after the design below: no change.

## Project Structure

### Documentation (this feature)

`spec.md`, `plan.md`, `research.md`, `data-model.md`, `quickstart.md`, `contracts/melody-harmonize.md`, `checklists/`, `tasks.md`

### Source Code (repository root)

```text
include/midigenesis/generators/harmonize.h, src/generators/harmonize.cpp   shared step harmonizeSong
src/cli/main.cpp                          the command uses it
src/mcp/tools/melody_tools.cpp            the tool
src/mcp/write_class.cpp                   the tool in the list of generating tools
tests/core_standalone/mcp_melody_harmonize_check.cpp, tests/cli/CMakeLists.txt   the test
docs/mcp/README.md, README.md             tool text and count
tests/ai/boundary/free-text-fields.tsv, generated tool catalogs and snapshots    records
```

**Structure Decision**: extend existing files; one new test file.

## Complexity Tracking

None.
