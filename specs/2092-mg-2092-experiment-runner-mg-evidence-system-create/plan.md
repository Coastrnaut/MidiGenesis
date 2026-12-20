# Implementation Plan: Append-only attempt ledger per stage (MG-2092)

**Branch**: `feat/g005-runner` | **Date**: 2026-12-19 | **Spec**: [spec.md](spec.md)

## Summary

Add `mg_evidence attempt-ledger append|list`: an append-only `<run dir>/attempts-ledger.jsonl` (schema
`mg.evidence.attempt/1`) that checks the existing file (every line an object of the schema, final LF), refuses a
duplicate (cell, attempt, status) or a backward attempt number, and appends one line by writing the old bytes plus the new
line. `lane-switch announce` records the refused attempt 1 (unless present) and the announced attempt 2 in the same
ledger; its ledger check runs before its first write.

## Technical Context

**Language/Version**: C++20 (MSVC on Windows of record; GCC/Clang on Linux and macOS)

**Primary Dependencies**: mg_evidence_lib (command table, file helpers, general secret-like argument check), mg_core JSON

**Storage**: `<run dir>/attempts-ledger.jsonl` (JSON Lines, LF)

**Testing**: CTest `backlog.cap_0488.ac01_append_attempt_attempt_ledger` (label `evidence`): a CMake script driving
`mg_evidence attempt-ledger` and `lane-switch announce` on planted run folders; the existing
`evidence.cli_backend.switch` test still passes

**Target Platform**: Windows x64 of record; Linux and macOS dev builds

**Project Type**: CLI command of the experiment runner (`mg_evidence`)

**Performance Goals**: an append on a 10 000-line ledger under 1 s (reads and checks the whole file once)

**Constraints**: Qt-free, offline, no provider, never rewrites an earlier byte; the attempt-1 log and `mg_evidence run`'s
`attempts.jsonl` are not touched

**Scale/Scope**: one new source file (attempt_ledger.cpp with a small header used by lane_switch.cpp), lane_switch.cpp
edit, registration, one test script

## Constitution Check

| Principle | Check | Result |
|---|---|---|
| I Native toolchains | C++/CMake only | Pass |
| II Local-first, offline, deterministic core | no network; output depends only on arguments and the file | Pass |
| III Modular engines | a new command plus a call from lane-switch | Pass |
| IV Verified MIDI correctness | not touched | Pass |
| V Proportionate verification | planted refusals and the planted switch with byte checks | Pass |
| VI Honest quality claims | the ledger records events, never outcomes it did not see | Pass |
| VII Provenance and privacy | no key or credential is read; secret-like notes are refused by the general check | Pass |

Post-design re-check: unchanged, all pass.

## Project Structure

### Documentation (this feature)

```text
specs/2092-mg-2092-experiment-runner-mg-evidence-system-create/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md
├── contracts/cli.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
tools/evidence/attempt_ledger.h, attempt_ledger.cpp   # ledger read/check/append + the command
tools/evidence/lane_switch.cpp                        # announce records attempts 1 and 2
tools/evidence/commands.h, commands.cpp, CMakeLists.txt
tests/evidence/g005/ledger.cmake                      # acceptance script
tests/evidence/CMakeLists.txt                         # registration
```

## Complexity Tracking

None.
