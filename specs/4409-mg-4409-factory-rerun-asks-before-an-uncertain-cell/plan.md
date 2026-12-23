# Implementation Plan: factory rerun asks before it sends an uncertain song again (MG-4409)

**Branch**: `feat/mg-4409-rerun-asks` | **Date**: 2026-12-23 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4409-mg-4409-factory-rerun-asks-before-an-uncertain-cell/spec.md`

## Summary

One check in the shared runner `runFactory` refuses a rerun whose song reads uncertain, unless the run options say that a person accepted it. The command sets that from
`--accept-uncertain`, the studio from the yes to its own question. The check runs before a route is resolved (so before any program starts) and again after the runner lock
was taken and dead sends were marked. `--detach` asks the same function before it starts the runner.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets), Qt 6 for the studio page only

**Primary Dependencies**: none new

**Storage**: the run folder; one more line kind in `events.log`; no change to `run.json`, `consent.json` or `record.json`

**Testing**: CTest: core.factory_run (tests/core_standalone/factory_run_check.cpp), a new cli.factory_rerun_uncertain (tests/cli/factory/test_factory_rerun_uncertain.cpp, both
programs over the stand-in for Claude Code), test_factory_panel

**Target Platform**: Windows x64 (record), Linux and macOS (development)

**Project Type**: desktop studio, command-line programs, Qt-free core

**Performance Goals**: none; one reading of the song's state per rerun

**Constraints**: mg_core stays Qt-free; no text that is sent changes; no approval text changes; running lanes keep their binaries

**Scale/Scope**: 5 source files, 3 test files, 2 guide pages

## Constitution Check

- II, offline core: the check is file reading in the Qt-free runner. PASS.
- III, safe integrations: "uncertain requests are never resent automatically" becomes true on the command line too. PASS.
- V, honest verification: tests use the stand-in and count its starts; nothing real is called. PASS.
- VII, privacy: the message holds the song's number, no title and no account data. PASS.
- Studio 2.0, durable work: earlier tries stay as written. PASS.

Checked again after the design: no change.

## Project Structure

### Documentation (this feature)

```text
specs/4409-mg-4409-factory-rerun-asks-before-an-uncertain-cell/
├── spec.md
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/rerun-refusal.md
├── checklists/requirements.md, send-safety.md
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/ai/factory.h      RunOptions.acceptUncertain; the function that says whether a rerun needs the acceptance
src/ai/factory/factory_run.cpp        that function; the two checks in runFactory (beside safetyStopOf, and after recoverSending); the event line
src/cli/factory_batch_cli.cpp         --accept-uncertain (flag, only for rerun); the option named in the refusal; --detach asks first; the dry-run line; the help
src/gui/factory_run_page.cpp          rerunSelected hands the yes to launch; a refusal refreshes the table
docs/cli/README.md                    rerun, uncertain and cli.network sections
docs/guides/troubleshooting.md        "After a crash"
tests/core_standalone/factory_run_check.cpp, tests/cli/factory/test_factory_rerun_uncertain.cpp (new), tests/cli/CMakeLists.txt, tests/gui/test_factory_panel.cpp
```

**Structure Decision**: no new module. `midigenesis`, `midigenesis_ws` and the studio already share `runFactory`; the rule lives there and nowhere else.

## Complexity Tracking

None.
