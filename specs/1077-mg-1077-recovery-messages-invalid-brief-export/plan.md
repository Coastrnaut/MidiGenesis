# Implementation Plan: Recovery messages for invalid brief and export failure

**Branch**: `round8/mg-1074-1077-taskpaths` | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1077-mg-1077-recovery-messages-invalid-brief-export/spec.md`

## Summary

A Qt-free recovery catalogue (`mg::shell::recoveryMessage(code, facts)`) returns a cause and an action sentence for
every brief refusal, wizard refusal and export failure code, with generic sentences for unknown codes. Five routes
show it in their existing status line with the detail in the tooltip, accessible description and log: the Compose
page (create refusal, Export MIDI failure), the quick-start wizard, the File export actions (bundle, production MIDI)
and the export assistant. Each export route goes through one counted entry point (`MainWindow::exportAttempts()`),
and a fault test injects missing folder, existing destination, write failure after the first file and read-only folder
per route, checking song unchanged, destination listing unchanged, no staging folder and one attempt. The production
writer gains the same `failAfterFile` test hook the bundle writer already has.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: mg_core (`mg::shell` catalogue; `exporter::exportProductionMidi`, `exportBundle`,
`runAssistantExport`), Qt 6 Widgets (mg_gui routes)

**Storage**: none new; test fault folders in a QTemporaryDir

**Testing**: new Qt-free `core.shell_recovery` (catalogue completeness and wording rules) and window test
`test_recovery_messages` (tests/gui glob, offscreen, RUN_SERIAL, TIMEOUT 300); existing export tests
(`*export_assistant*`, `*bundle*`, `*production*`) stay green

**Target Platform**: Windows x64 of record; read-only folder case: POSIX permission bits on Linux/macOS; on Windows a
deny-write ACL is not set by the test (no system settings changed), so the case is recorded "not run (platform)"

**Project Type**: desktop application plus Qt-free core

**Performance Goals**: none

**Constraints**: no retry, no resend, no provider contact; messages contain no internal code and no full path; song
and revision unchanged; writers' staging behaviour unchanged except the new test hook (default off, byte-identical
output)

**Scale/Scope**: ~23 codes; 5 routes; ~8 files

## Constitution Check

| Principle | Check | Result |
|-----------|-------|--------|
| I Native toolchains | C++/CMake only | PASS |
| II Offline, Qt-free core | Catalogue in mg_core without Qt; no network | PASS |
| IV Verified MIDI correctness | Writers unchanged; hook default off keeps exports byte-identical (existing export goldens) | PASS |
| V Test-first | Catalogue check and fault test before route changes | PASS |
| VI Honest quality | Read-only case "not run" where not simulable; wording comprehension "not evaluated" | PASS |
| VII Privacy | No full paths in visible messages | PASS |
| Studio 2.0 control | Failures never change the song; no automatic resend | PASS |

## Project Structure

### Documentation (this feature)

```text
specs/1077-mg-1077-recovery-messages-invalid-brief-export/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/recovery-catalogue.md
└── tasks.md
```

### Source Code

```text
include/midigenesis/shell/recovery.h, src/shell/recovery.cpp   # catalogue (Qt-free)
include/midigenesis/export/production_midi.h, src/export/production_midi.cpp  # ProductionOptions::failAfterFile (test hook)
src/gui/simple_compose_page.cpp        # create refusal + Export MIDI failure through the catalogue
src/gui/quick_start_wizard.cpp         # wizard refusals through the catalogue
src/gui/mainwindow.cpp/.h              # File export actions through the catalogue; exportAttempts() counter
src/gui/export_assistant_dialog.cpp    # plan and run failures through the catalogue
src/CMakeLists.txt                     # recovery.cpp in mg_core
tests/core_standalone/shell_recovery_check.cpp + tests/shell.cmake  # core.shell_recovery
tests/gui/test_recovery_messages.cpp + tests/qt/CMakeLists.txt      # RUN_SERIAL TIMEOUT 300
```

**Structure Decision**: wording in one Qt-free table (testable without a window); routes only format and place it.

## Complexity Tracking

Not applicable.
