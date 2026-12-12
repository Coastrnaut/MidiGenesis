# Implementation Plan: Lock override records the real actor

**Branch**: `feat/mg-1226-1239-workspace` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1226-mg-1226-lock-override-records-the-real-actor/spec.md`

## Summary

The workspace service records `user:lock-override` for every command-line lock clear made with
`--allow-lock-override`. The command-line hosts now classify their caller (person at a terminal, script, agent
session) and pass that driver with the `Actor`; the service writes one of three override authors
(`user:lock-override`, `script:lock-override`, `agent-session:lock-override`) and reads all three back as valid
person-typed authors. The combined clear-and-edit commit keeps the existing permission checks (only a permitted
caller passes; `lock_change` never carries content) and gains a planted-failure test.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang)

**Primary Dependencies**: none new; mg_core (workspace service), studio command family, midigenesis_ws

**Storage**: the existing revision `author` column (1..32 bytes) and the `revision.committed` event; no migration

**Testing**: Qt-free core check (`core.workspace_lock_override_actor`), the existing `core.workspace_service_standalone`,
`cli.studio_edit_*` lock fixtures and `workspace_qt` `test_ws_cli`

**Target Platform**: Windows x64 (record), Linux and macOS (development)

**Project Type**: desktop application with a command line and a Qt-free core library

**Performance Goals**: classification costs one `isatty` call and three environment reads per process (cached)

**Constraints**: mg_core stays Qt-free; the caller is never read from a request payload; Windows outputs of every
command that clears no lock stay byte-identical

**Scale/Scope**: about 10 source files, one new core check

## Constitution Check

- I. Native toolchains: plain C++ and CMake; `_isatty`/`isatty` behind one platform seam. PASS
- II. Local-first, deterministic core: no network; the classifier is a pure function of (terminal flag, environment);
  the probe is only in the host path. PASS
- V. Test-first: the new core check covers all three drivers and the planted "every caller is the person" recorder
  (asserted by distinct labels). PASS
- VI. Honest quality: the record no longer claims a person for a script or agent. PASS
- VII. Provenance: the author label is provenance; old records keep reading as before. PASS
- Studio 2.0 (single workspace service, lock checks, person-only unlock): unchanged rules; only the label changes. PASS

## Project Structure

### Documentation (this feature)

```text
specs/1226-mg-1226-lock-override-records-the-real-actor/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/override-author.md
└── tasks.md (speckit-tasks)
```

### Source Code (repository root)

```text
include/midigenesis/workspace/service.h     CliDriver, override author constants, Actor::cli(flag, driver)
include/midigenesis/workspace/cli_driver.h  classifyCliDriver (pure) and detectedCliDriver (host probe)
src/workspace/cli_driver.cpp                classifier and probe
src/workspace/service.cpp                   override author by driver; metadata reads the three labels
src/workspace/commands.cpp                  hostActor(Cli) uses the detected driver
src/orchestration/provenance_badges.cpp     badge per override author
src/cli/studio/*.cpp, src/cli_ws/ws_cli.cpp hosts pass the detected driver
tests/core_standalone/workspace_lock_override_actor_check.cpp  new core check
tests/workspace/CMakeLists.txt              registration
tests/core_standalone/workspace_service_check.cpp, tests/workspace_qt/test_ws_cli.cpp  author expectations
```

**Structure Decision**: the classifier lives in mg_core (pure, testable); the only side-effecting probe reads the
environment and the standard-input terminal flag, which mg_core already may do (no filesystem, Qt or network).

## Complexity Tracking

None.
