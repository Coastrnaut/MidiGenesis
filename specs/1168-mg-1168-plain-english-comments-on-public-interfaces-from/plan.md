# Implementation Plan: Plain-English comments on public interfaces

**Branch**: `round8/specs` (spec folder `specs/1168-mg-1168-plain-english-comments-on-public-interfaces-from`) | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1168-mg-1168-plain-english-comments-on-public-interfaces-from/spec.md`

## Summary

Add `mg_repo_check header-comments`. It scans the 534 headers under include/ (count at 3294afcef) for public
declarations and checks each has a plain comment (FR-010, FR-011). It also reads one command table per tool (mg_ledger,
mg_evidence, mg_repo_check, job_run), where each row's description field feeds both `--help` and the check (FR-012).
A baseline file lets the count shrink subsystem by subsystem, and the gate fails only on growth until the count
reaches 0 (FR-009). Then comments are written per subsystem in separate commits, removing history notes. Pinned
files are listed and never edited.

## Technical Context

**Language/Version**: C++20 (mg_repo_check and the four tools; comments only in include/)

**Primary Dependencies**: MG-1029/1030 (headers in final place); `mg_ledger registration-paths`; `*frozen.json` lists

**Storage**: baseline `tools/repo_check/header-comments-baseline.txt` (`count N`); fixtures `tests/governance/header_comments/planted/`

**Testing**: `governance.header_comments`, `governance.header_comments_negative`; existing tool help tests

**Target Platform**: Windows x64 of record; Linux and macOS CI

**Project Type**: check plus documentation pass

**Performance Goals**: under 30 s over include/ and tools/

**Constraints**: comments only (FR-008); no regex in the scanner; pinned files unchanged; mg_core stays Qt-free

**Scale/Scope**: 534 public headers, 4 tools' command tables

## Constitution Check

| Principle | Status | Note |
|---|---|---|
| I Native toolchains | PASS | C++ check |
| III Qt-free core | PASS | comments only |
| V Test-first evidence | PASS | planted fixtures per FR-007 |
| Evidence integrity | PASS | pinned files listed, never edited |

## Project Structure

```text
specs/1168-mg-1168-plain-english-comments-on-public-interfaces-from/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/header-comments-check.md
└── tasks.md

tools/repo_check/checks/header_comments.cpp
tools/repo_check/header-comments-baseline.txt
tools/{ledger,evidence,repo_check,job_run}/ command tables (description field)
tests/governance/header_comments/{planted/, header_comments.cmake}
include/midigenesis/** (comments only)
```

## Phase outputs

[research.md](research.md), [data-model.md](data-model.md), [contracts/header-comments-check.md](contracts/header-comments-check.md), [quickstart.md](quickstart.md)

## Post-design Constitution Check

Unchanged, all PASS.

## Complexity Tracking

None.
