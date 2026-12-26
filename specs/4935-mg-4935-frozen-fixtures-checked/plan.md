# Implementation Plan: The frozen fixture files are checked in every gate (MG-4935)

**Branch**: `feat/mg-4935-frozen-fixtures-checked` | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

## Summary

`mg_repo_check fixture-manifest` gets the option `--main`. It runs the existing rules on the main set and leaves out every
rule that opens the seal file, walks the sealed folder or reads the results folder. One gate test runs it on the committed
files and on changed copies. The page beside the files names that test.

## Technical Context

**Language/Version**: C++20 (Qt-free `mg_repo_check`), CMake script for the test
**Primary Dependencies**: none new
**Storage**: copies under the build folder only
**Testing**: `backlog.mg_4935.ac01_frozen_fixtures_checked` (gate tier by its prefix)
**Target Platform**: Windows, Linux, macOS
**Project Type**: development tool
**Performance Goals**: at most 10 s for the whole test (SC-004)
**Constraints**: no path of the sealed set opened, listed or looked for; the committed files are never written
**Scale/Scope**: 74 files, six runs of the program

## Constitution Check

Qt-free C++ and CMake only, no Python, offline, no provider, no product code. No frozen file changes. Pass, before and after design.

## Design

| Rule of the existing check | With `--main` |
|---|---|
| 1. hash and size per listed file, missing and unlisted files, line endings | main set and target schema; the row of the seal file is not opened |
| 1. hash over the list, authorship, run seeds | unchanged (read from the list only) |
| 1. list equals its regeneration | kept; the seal row and the seal reference are taken from the list and must agree with each other |
| 2 to 5. counts, draw, prose, songs, seed list | unchanged |
| 6. seal reference and sealed folder | left out |
| 7. recorded results | left out |
| 8. no imitation request | unchanged |

`--main` cannot be combined with `--all`, whose planted cases copy the seal file: exit 2.

## Project Structure

```text
tools/repo_check/checks/fixture_manifest.cpp      option --main
tests/repo_check/batches/mg-4935.cmake            registration
tests/repo_check/mg_4935/frozen_fixtures.cmake    the test: real files, untouched copy, four changed copies
tests/fixtures/r6/README.md                       names the test (this page is not in the list of hashes)
tests/governance/gate_core_step/core-step-dropped-tests.tsv   one row (generated list, last commit)
```

## Complexity Tracking

None.
