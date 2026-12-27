# Implementation Plan: Usage state per login

**Branch**: `feat/mg-4198-usage-state-per-login` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4198-mg-4198-usage-state-per-login/spec.md`

## Summary

The usage state of MG-3929 and MG-4108 moves from one file per share folder into one file per login,
`midigenesis-claude-usage-state-v4-<16 hex digits of the login key>.json`, with an unchanged content format. The
Qt route works out the path from the login key it already computes, takes the previous file over once for the login
it names, and refuses with `cli.usage.state_unreadable` when the login's file (or, before a takeover, the previous
file) exists but cannot be read; no write ever replaces such a file. The decision function, the locks and the turn stay
as they are.

## Technical Context

**Language/Version**: C++20 (MSVC on Windows of record; GCC/Clang and Apple Clang build the same code)

**Primary Dependencies**: mg_core (Json, sha256 login key, file-name function) and Qt 6 Core (QLockFile, QSaveFile,
QFileInfo) in src/qt only

**Storage**: per-login files in the share folder; the previous `midigenesis-claude-usage-shared-v3.json` is read only

**Testing**: CTest `test_claude_cli_usage_reader` (route with the planted stand-in, made-up clock and real-clock lanes),
`core.cli_usage_reader` (file name), `cli.factory_auto_usage` and `cli.factory_reset_wait` (file-name updates),
`governance.interface_index`

**Target Platform**: Windows x64 of record; Linux and macOS build the same code (no platform seam)

**Project Type**: desktop studio plus CLI tools

**Performance Goals**: one more existence check per look; the takeover is one copy, once per login

**Constraints**: mg_core stays Qt-free; no real `claude` in any test; no credential or Claude Code settings file read;
the file name holds only the hash

**Scale/Scope**: about 60 lanes of one login plus lanes of a second login on one machine

## Constitution Check

- I Platforms: no platform seam; Windows output unchanged apart from the file name. Pass.
- II Qt-free core: the file-name function is in src/ai (mg_core, no Qt); file handling stays in src/qt. Pass.
- Offline default / CLI amendment: no outbound connection; the stand-in only; no credential read (FR-002). Pass.
- Spec Kit and tests: one spec folder, targeted tests on the touched areas. Pass.

Re-check after design: unchanged, pass.

## Project Structure

### Documentation (this feature)

```text
specs/4198-mg-4198-usage-state-per-login/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/usage-state-files.md
└── checklists/
```

### Source Code (repository root)

```text
include/midigenesis/ai/cli_usage_reader.h   # kUsageSharedFileNameV3, usageStateFileName(), kUsageStateUnreadableCode
src/ai/cli_usage_reader.cpp                 # usageStateFileName()
src/qt/cli_studio_route.cpp                 # per-login path, takeover, unreadable refusal, guarded writes, log login
include/midigenesis/qt/cli_studio_route.h   # comments and one private helper
tests/qt/test_claude_cli_usage_reader.cpp   # existing slots on the login's file; four new slots
tests/cli/factory/test_factory_auto_usage.cpp, test_factory_reset_wait.cpp   # file-name updates
```

**Structure Decision**: the existing route and reader; no new library or target.

## Complexity Tracking

None.
