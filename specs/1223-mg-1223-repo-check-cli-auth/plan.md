# Implementation Plan: Repo check for CLI auth (MG-1223)

**Branch**: `feat/mg-1220-1224-cli-lanes` | **Date**: 2026-12-11 | **Spec**: [spec.md](spec.md)

## Summary

One mg_repo_check subcommand `cli-auth` (tools/repo_check/checks/cli_auth.cpp, MG_REPO_CHECK) with a pure line scanner
`scanText(path, text) -> defects`, a scope filter over `listFiles`, and planted self-test cases built in a `TempTree`.
Two CTest tests in a new batch file tests/repo_check/batches/r8-mg1223.cmake (globbed, no shared list edited).

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: repo_check helpers (listFiles, readText, Reporter, TempTree,
Cases) | **Storage**: none | **Testing**: `governance.r8_cli_auth_selftest` (planted) and `governance.r8_cli_auth` (real
tree) | **Target Platform**: Windows, Linux, macOS | **Constraints**: standard library and mg_core JSON only, no process,
no network (repo_check.h); no regex needed (plain substring tests) | **Scale/Scope**: about 200 lines

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchains | Pass: C++ check, CTest registration |
| II Offline | Pass: text scan only |
| V Test-first | Pass: planted failing and legitimate cases |
| VII Privacy | Pass: no credential file opened; the check only names the path pattern |

Post-design: pass.

## Project Structure

```text
tools/repo_check/checks/cli_auth.cpp
tests/repo_check/batches/r8-mg1223.cmake
```

## Complexity Tracking

None.
