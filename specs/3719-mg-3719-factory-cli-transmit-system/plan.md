# Implementation Plan: Factory CLI transmit check includes the system prompt; honest reached_model

**Branch**: `fix/mg-3719-factory-transmit` | **Date**: 2026-12-18 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/3719-mg-3719-factory-cli-transmit-system/spec.md`

## Summary

One Qt-free composition rule, `cliTransmittedText(system, stdin)` (system text, a blank line, standard input; standard
input alone without a system text), is declared beside `buildCliArgs` and used by the CLI invoker (`runClaudeCli`), the
factory CLI route's transmit check and the studio preview's `transmittedText()`. The factory route builds its expected
bytes from the planned request's system text and user turn with that rule (FR-001..FR-003). The CLI provider exposes
whether its last run started and which model its stream reported; the factory route's send outcome carries both, and the
runner uses them for `reached_model` and `model_served` on the CLI route (FR-004..FR-006). The run result carries cell 1's
system text and `factory plan` prints it as its own block before the request block (FR-007). No planned byte, hash or
plan sha256 changes (FR-008).

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets)
**Primary Dependencies**: mg_core (Qt-free: `ai/claude_cli.h`, factory runner), mg_qt (CLI invoker, provider, factory route)
**Storage**: run folders (`run.json`, `cells/NNN/request.txt|system.txt`, `attempt-K/record.json`); unchanged layout
**Testing**: CTest; `cli.factory_cli_route` (fake claude, process level plus in-process invoker case), `test_claude_cli_*`, studio CLI preview tests, factory core checks
**Target Platform**: Windows x64 (record), Linux/macOS dev
**Project Type**: desktop application + CLI
**Performance Goals**: n/a (one string concatenation per send)
**Constraints**: mg_core stays Qt-free; no real provider call in tests; studio `cli.preview_mismatch` and `sent_sha256` unchanged
**Scale/Scope**: about 6 source files, 1 test file

## Constitution Check

- I Native toolchains: C++/CMake only. PASS
- II Local-first, Qt-free core: the composition rule lives in the Qt-free `ai/claude_cli.h`; no network. PASS
- III Safe optional integrations: the transmit guard becomes correct, never weaker (any byte difference still refuses). PASS
- V Proportionate verification: test-first targeted tests through the fake claude. PASS
- VI Honest claims: `reached_model`/`model_served` no longer claim a model on refused sends. PASS
- VII Provenance/privacy: no new logging of prompt text; the dry run prints only what the operator already approves. PASS

Re-check after design: PASS (no new dependency, no schema change).

## Project Structure

### Documentation (this feature)

```text
specs/3719-mg-3719-factory-cli-transmit-system/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/transmit.md
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/ai/claude_cli.h        # + cliTransmittedText()
src/ai/provider/claude_cli_args.cpp        # its definition
src/qt/claude_cli.cpp                      # invoker uses it for checkTransmitted
include/midigenesis/qt/cli_studio_route.h  # transmittedText() uses it
include/midigenesis/qt/claude_cli.h        # provider: lastStarted(), lastStreamModel()
src/qt/claude_cli_provider.cpp
include/midigenesis/qt/factory_cli_route.h # + makeFactoryTransmitCheck() (test seam, same check the route uses)
src/qt/factory_cli_route.cpp               # expected bytes from system + user; outcome facts
include/midigenesis/ai/factory.h           # SendOutcome.reachedModel; RunResult.cell1System
src/ai/factory/factory_run.cpp             # reached_model / model_served from the outcome; cell1System
src/cli/factory_batch_cli.cpp              # dry-run system block
tests/cli/factory/test_factory_cli_route.cpp
tests/cli/CMakeLists.txt                   # link mg_qt for the in-process case
```

**Structure Decision**: existing modules only; no new files in src/.

## Complexity Tracking

None.
