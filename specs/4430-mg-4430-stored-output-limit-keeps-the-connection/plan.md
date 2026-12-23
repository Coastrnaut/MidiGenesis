# Implementation Plan: A stored output limit keeps the local connection's values (MG-4430)

**Branch**: `fix/mg-4370-4430-lost-edits` | **Date**: 2026-12-23 | **Spec**: [spec.md](spec.md)

## Summary

Three places replace all local values by the first ones when the output limit does not fit: the save, the read, and the making of a request's
connection. All three now check each value only against its own range. The check of the two numbers together stays where a person or a derived
model sets the context length. The Models panel says when they do not fit.

## Technical Context

**Language/Version**: C++20, Qt 6 (Core, Widgets)

**Primary Dependencies**: none new

**Storage**: the same keys of the settings file, [data-model.md](data-model.md)

**Testing**: the existing program `test_provider_settings` and one new studio test file (offscreen), through CTest

**Target Platform**: Windows (of record), Linux, macOS

**Project Type**: desktop application

**Performance Goals**: none

**Constraints**: a request that does not fit is never sent; no request is made by a save

**Scale/Scope**: 4 source files, 1 header comment, 2 test files, 1 guide page

## Constitution Check

| Principle | Result |
|---|---|
| I Native toolchains | plain C++ and Qt; nothing depends on a platform |
| II Offline, deterministic core | mg_core is not touched; nothing contacts a server |
| III Safe integrations | stricter than today: a request that does not fit is refused, where it was sent unchecked after the reset |
| V Honest verification | red before the repair, one planted fault per rule; what has not run is said |
| VI No unsupported claims | the guide says what happens; lost values of earlier versions are not promised back |
| VII Privacy | no new stored value; the message holds two numbers |

No violation. Checked again after Phase 1: the same.

## Project Structure

```text
include/midigenesis/qt/providersettings.h    comment of validateLocalModelSettings; localLimitProblem()
src/qt/providersettings.cpp                  read, save, localConfigFrom; localLimitProblem()
src/qt/ai_account.cpp                        updateLocalConnection checks a changed context length only
src/qt/provider_parameters.cpp               Apply lowers the limit only when it changed the context length
src/gui/panels.cpp                           the status line; the workaround in readStored goes away
tests/qt/test_provider_settings.cpp          one expectation changes (a damaged value alone goes back); a request of 9000 against 8192
tests/gui/test_mg4430_limit_keeps_connection.cpp   new
tests/qt/CMakeLists.txt
docs/guides/ai-composer.md
```

**Structure Decision**: the rule sits in the settings code, so every window, program and command gets it. No page keeps a rule of its own.

## Order of work

1. Tests. 2. Settings code. 3. Account service and parameters. 4. Panel. 5. Guide. 6. Planted faults as patches.

## Complexity Tracking

None. The workaround of MG-4318 in the Models panel is removed.
