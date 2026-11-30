# Implementation Plan: MG-318 Stable workspace identity

**Branch**: `worktree-agent-abdf3ed4e67dba437` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Add a Qt-free `workspace` module to `mg_core` with typed RFC 9562 v7 identifiers (11 kinds, prefixed text),
a thread-safe monotonic ID generator with injectable clock and randomness, UTC millisecond timestamps with a fixed
ISO-8601 text form, a canonical-JSON project identity record and a v1 project-file metadata stamp. Proven by a
core-only standalone check (`core.workspace_identity_standalone`) that runs in every preset.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX
**Primary Dependencies**: mg_core only (core/json, core/result, core/score, core/project for the export/import test)
**Storage**: none (identity values; v1 project file used only to prove export/import preservation)
**Testing**: standalone executable `workspace_identity_core_check` (pattern of `composer_workbench_core_check`)
**Target Platform**: Windows x64; Qt-free core preset
**Performance Goals**: 200,000 IDs across 8 threads in well under 5 s
**Constraints**: no Qt, no network, no new third-party code; deterministic tests via injected clock/random
**Scale/Scope**: 2 headers, 2 sources, 1 test, CMake module list + test registration

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | Pass |
| II Qt-free deterministic core | Pass: module in mg_core, no Qt/network; randomness injectable for deterministic tests |
| III Modular | Pass: new `workspace` module inside the core boundary per ADR R3-0001 |
| V Test-first | Pass: check written and run red (missing header) before implementation |
| VI Honest | Pass: no durability claim; IDs are not authorization |
| VII Privacy | Pass: IDs contain no names, paths or user data (v7 holds only a millisecond timestamp + random bits) |

Post-design: unchanged.

## Project Structure

### Documentation (this feature)

```text
specs/318-mg-318-stable-workspace-identity/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/identity-api.md
├── checklists/requirements.md, checklists/identity-quality.md
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/workspace/ids.h        # IdKind, Uuid, Id<K>, aliases, IdGenerator, ProjectIdentity, stamp helpers
include/midigenesis/workspace/utc_time.h   # UtcTime, formatUtc, parseUtc, utcNow
src/workspace/ids.cpp
src/workspace/utc_time.cpp
src/CMakeLists.txt                          # add `workspace` to MG_CORE_MODULES
tests/core_standalone/workspace_identity_check.cpp
tests/CMakeLists.txt                        # core.workspace_identity_standalone
```

**Structure Decision**: new core module directory `workspace` (ADR R3-0001 placement).

## Complexity Tracking

None.
