# Implementation Plan: The preview's tempo is the tempo in the written file (MG-4284)

**Branch**: `fix/mg-4283-4285-true-messages` | **Date**: 2026-12-23 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4284-mg-4284-preview-tempo-equals-written/spec.md`

## Summary

The preview calls the tempo-word reading without naming the newer route, so it gets the older one. It now names it. The line that explains the
tempo takes the word's range from the same result instead of looking the word up again.

## Technical Context

**Language/Version**: C++20 (MSVC, presets windows-msvc-ninja)

**Primary Dependencies**: mg_core only; no new library

**Storage**: none

**Testing**: a CMake script with the real command that reads the tempo from the bytes of the written file; core check of the preview

**Target Platform**: Windows x64 is of record; Linux and macOS build the same code

**Project Type**: CLI and core library

**Performance Goals**: unchanged

**Constraints**: JSON schema `mg.brief_readback/1` unchanged; no byte of a written file changes

**Scale/Scope**: 2 source files, 2 test files, 1 registration

## Constitution Check

*GATE: checked before Phase 0 and again after Phase 1.*

- I and II, native, offline, deterministic: no new dependency, no connection, songs unchanged. PASS
- V, proportionate and honest verification: red check first, then the fix; the fault as a patch outside the repository. PASS
- VI, no unsupported claims: the feature removes a false claim. PASS
- VII, provenance and privacy: not touched. PASS

## Project Structure

### Documentation (this feature)

```text
specs/4284-mg-4284-preview-tempo-equals-written/
├── spec.md  plan.md  research.md  quickstart.md  tasks.md
├── contracts/tempo-line.md
└── checklists/
```

There is no data-model.md: no stored data changes.

### Source Code (repository root)

```text
src/ai/brief_readback.cpp                      the route, the range in the text line
include/midigenesis/ai/brief_readback.h        two range values beside the preset (not in the JSON), comment
tests/cli/brief_read_back.cmake                case "tempo": preview against written file
tests/cli/CMakeLists.txt                       its registration
tests/core_standalone/brief_readback_check.cpp the four kinds of words
docs/guides/engines.md                         one sentence on the preview
```

**Structure Decision**: the smallest change at the one wrong call. The default route of the shared reading stays, because stored songs use it.

## Complexity Tracking

None.
