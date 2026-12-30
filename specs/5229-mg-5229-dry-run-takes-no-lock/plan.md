# Implementation Plan: A dry run takes no run lock and reads no key ring

**Branch**: `feat/mg-5229-dry-run-takes-no-lock` | **Date**: 2026-12-29 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `/specs/5229-mg-5229-dry-run-takes-no-lock/spec.md`

## Summary

A real dry run with a share gets its share name and its caps, but no path to a live record. Each place that would read an amount says instead that it was not read. The run lock is made only for a run that needs it.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: none new

**Storage**: none new; one new field in `dry-run.json` and in the `preflight.json` of a dry run

**Testing**: QtTest in the existing test of the approvals and dry runs; the existing seam of a lock that can't be made; a new count of the locks asked for; planted records in a test folder

**Target Platform**: Windows x64, Linux x64, macOS arm64

**Project Type**: command-line tool

**Performance Goals**: none; a dry run opens fewer files than before

**Constraints**: no test takes the real run lock by its real name, because a paid lane may be running on the same computer

**Scale/Scope**: about 60 lines in one source file

## Constitution Check

*GATE: passed before research and after the design.*

| Principle | How it is met |
|---|---|
| I Toolchains | C++ and CMake only |
| II Local-first, Qt-free core | nothing is sent; the core isn't touched |
| III Privacy and no silent send | no key and no key list is opened by a dry run |
| V Honest verification | the plan says what was not checked; nothing is called red or green without a log |

## Project Structure

### Documentation (this feature)

```text
specs/5229-mg-5229-dry-run-takes-no-lock/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md
├── contracts/dry-run-plan.md
└── checklists/
```

### Source Code (repository root)

```text
tests/tools/real_validation.cpp                    the tool: share without records, plan texts, lock only when needed
tests/tools/real_validation.h                      the count of the locks asked for (tests)
tests/qt/test_real_validation_authz.cpp            the new cases
tests/qt/CMakeLists.txt                            backlog.mg_5229.<name>
```

**Structure Decision**: the paid client lives in `tests/tools`; the program `mg_real_run` is built from it. Its callers are the person's command lines.

## The change, step by step

1. Resolving the share: for a real dry run it stops after the caps, before the first path. The share is marked "amounts not read".
2. The run lock is made only when a real run or a key check needs it.
3. The caps of the plan, the credit gate, the limits and the preflight of `production` compare the run alone and say what was not read.
4. `--spend-records`: the path checks, then no file.
5. A folder that holds a run is refused before the first file, and a dry run adds nothing to a result.

## Complexity Tracking

No violation to justify.
