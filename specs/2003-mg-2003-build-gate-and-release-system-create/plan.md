# Implementation Plan: Hashed research and evidence files keep their hash in a Windows checkout

**Branch**: `feat/g-leftovers` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/2003-mg-2003-build-gate-and-release-system-create/spec.md`

## Summary

Three broad lines near the top of `.gitattributes` pin the scope to LF; every more exact line below them still wins. A
CMake script makes a Windows-style checkout of the scope into the build folder and compares each file with its blob.

## Technical Context

**Language/Version**: Git attributes; CMake script 3.25

**Primary Dependencies**: Git, already needed by the repository checks

**Storage**: a scratch folder under the build tree, removed at the end

**Testing**: CTest `governance.hashed_files_lf` with planted repositories in the same run

**Target Platform**: Windows x64 of record; Linux and macOS give the same result because the script sets the option

**Project Type**: repository rule and check

**Performance Goals**: under the default test limit of 300 s for 644 files (14 s measured)

**Constraints**: no stored content changes; the person's Git index and settings are not written; tracked files only

**Scale/Scope**: `docs/lab`, `scripts/experiments/**/*.json` and `specs/*/evidence/**/*.json` (644 files on 2026-12-21)

## Constitution Check

*GATE: passed before research and again after design.*

| Principle | Status |
|---|---|
| I. Native toolchains | Pass: Git and CMake only |
| II. Local-first, deterministic core | Not touched; no network |
| III. Modular engines | Not touched |
| IV. MIDI correctness | Not touched |
| V. Proportionate, honest verification | Pass: the check proves itself on a planted repository |
| VI. Honest quality claims | Pass: scripts outside the scope are named in the spec |
| VII. Provenance | Pass: recorded hashes stay checkable |

## Project Structure

```text
.gitattributes                                  three pins
tests/governance/hashed_files_lf.cmake          the check
tests/governance/CMakeLists.txt                 registration
tests/gate_scope.cmake                          the name in the product gate's list
```

**Structure Decision**: a CMake script, because `mg_repo_check` starts no other program by rule.

## Complexity Tracking

None.
