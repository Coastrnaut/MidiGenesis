# Implementation Plan: Usage-read limit for the whole share folder

**Branch**: `feat/mg-4108-usage-read-folder-limit` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4108-mg-4108-usage-read-folder-limit/spec.md`

## Summary

The login's shared usage file (MG-3929) gets three more facts: the open start record, the time the next read is due
after eight failures in a row, and the folder stop after a suspected model reply. One Qt-free decision function in
`mg::ai` takes the parsed file, this run's charged count and the clock, and says what a lane does next (use a reading,
count a failure, wait, refuse with the folder limit or the folder stop, or write a start record and read). The Qt route
only reads and writes the file under its locks and runs the stand-in; the clearing command is handled by the
`midigenesis_ws` host, which owns the route.

## Technical Context

**Language/Version**: C++20 (MSVC on Windows of record; GCC/Clang and Apple Clang on the development platforms)

**Primary Dependencies**: mg_core (Json, Result) for the decision and the file text; Qt 6 Core (QLockFile, QSaveFile,
QProcess) in src/qt only

**Storage**: the shared file `midigenesis-claude-usage-shared-v3.json` in the share folder (schema mg.cli_usage_shared/3; the /2
drop's file is never touched, FR-016)

**Testing**: CTest: `core.cli_usage_reader` (decision table, file text), `test_claude_cli_usage_reader` (route with the
planted stand-in and a made-up clock), `cli.factory_auto_usage` (pause lines), `governance.interface_index`

**Target Platform**: Windows x64 of record; Linux and macOS build the same code (no platform seam needed: the
delete-sharing reader stays under `_WIN32`)

**Project Type**: desktop studio plus CLI tools

**Performance Goals**: a look costs one small file read; a decision is pure and constant time

**Constraints**: mg_core stays Qt-free; no real `claude` in any test; no new outbound connection; the start record
holds no report text, figure source text or account data

**Scale/Scope**: up to about 60 lanes of one login on one machine (the MG-3929 test size)

## Constitution Check

- I (native toolchains): no new tool or dependency. Pass.
- II (local-first, deterministic core): the decision is a pure function of the file, the charged count and the clock;
  core stays Qt- and network-free. Pass.
- III (safe optional integrations): the usage read is part of the opt-in Claude Code route; the change only starts
  fewer reads and never sends anything. Pass.
- V (proportionate verification): planted stand-in and a made-up clock; every rule has its own test and a planted
  fault. Pass.
- VI (honest claims): every pause names its reason and the count; "3 instead of 2" stays "cause not proven". Pass.
- VII (privacy): the file holds times, numbers, a lane number and a pid; no key, token, path or account name. Pass.

Re-check after design: unchanged, pass.

## Project Structure

### Documentation (this feature)

```text
specs/4108-mg-4108-usage-read-folder-limit/
├── spec.md
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/folder-limit.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/ai/cli_usage_reader.h   # SharedUsage v3 fields, UsageStep decision, constants
src/ai/cli_usage_reader.cpp                 # parse/text v3, decideUsageStep()
include/midigenesis/qt/cli_studio_route.h   # clearSuspectedStop()
src/qt/cli_studio_route.cpp                 # look via decideUsageStep, start record, end record, dead-lane count
src/cli_ws/factory_host.{h,cpp}             # `factory usage --clear-suspected`; the factory's usage reader
src/cli_ws/ws_cli.cpp                       # dispatches the clearing command to the host
src/cli/factory_batch_cli.cpp               # help text
tests/ai/cli_usage_reader_check.cpp         # decision table
tests/qt/test_claude_cli_usage_reader.cpp   # lanes with the stand-in and a made-up clock
tests/cli/factory/test_factory_auto_usage.cpp  # the clearing command through midigenesis_ws
docs/cli/README.md                          # the rules, the codes, the clearing command
```

**Structure Decision**: the rules live in one pure function in `mg::ai` so the core check can test every case without
Qt; the route keeps only file and process work.

## Complexity Tracking

None.
