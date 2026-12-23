# Implementation Plan: Factory CLI arms may name a model alias

**Branch**: `feat/factory-model-alias` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/3909-mg-3909-factory-model-alias/spec.md` (MG-3909)

## Summary

A `cli` factory arm may name `opus`, `sonnet` or `haiku`. The arm parser accepts the alias and pins `model_alias` in
the arm (so the plan hash and the label change only for alias arms). The CLI argument builder accepts the three aliases
only when its caller opts in (the factory CLI route); the stream parser checks the alias family and the in-cell model
consistency. The runner keeps the run folder's resolved model in `model-resolved.json`, records a boundary and pauses
with `factory.model.resolved_changed` when a later cell is answered by another model, and `factory consent` accepts the
pending boundaries. A new no-send `factory models [--claude PATH] [--json]` scans the installed CLI package file for
model ids (bounded chunked string scan) and reports the version and the likely alias resolutions.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang presets); CMake 3.25+

**Primary Dependencies**: mg_core (Qt-free: factory, CLI args/stream parser, catalogue scan); Qt 6 only in src/qt
(the CLI provider and the factory CLI route) and the Qt test programs

**Storage**: run-folder files: `run.json` (pinned arm gains `model_alias`), `model-resolved.json` (new),
`consent.json` (gains `model_boundaries_accepted` only when boundaries were pending), attempt `record.json`

**Testing**: CTest. New `core.factory_model_alias` (Qt-free, in-process route stub, planted package files) and
`cli.factory_model_alias` (midigenesis_ws over the planted fake claude with a per-call fixture sequence, and
`factory models` over a planted package folder). Existing factory, cli_send, cli_args, cli_usage, mg3769 and mg3773
tests unchanged.

**Target Platform**: Windows x64 (record), Linux and macOS dev

**Project Type**: desktop app + CLI tools

**Performance Goals**: `factory models` scans a 330 MB native executable in a few seconds (8 MiB chunks, 512 MiB cap)

**Constraints**: no network, no program start in `factory models`, nothing read under `.claude`; fixed-id outputs
byte-identical; Qt-free core

**Scale/Scope**: about 6 source files changed, 2 new source files, 1 new core test, 1 new Qt test, 2 new fixtures, the
fake's fixture sequence

## Constitution Check

- **I. Native toolchains**: C++/CMake only; no new scripting. PASS.
- **II. Local-first, offline, deterministic core**: the catalogue scan and the boundary logic live in mg_core with no
  Qt and no network; `factory models` starts nothing. PASS.
- **III. Safe optional integrations**: the CLI route keeps every guard (consent, usage reading, API-key refusal, never
  `--bare`); no silent switch: a model change pauses and needs a new consent. PASS.
- **V. Proportionate, honest verification**: planted fake claude and planted package only; mocks are never evidence.
  PASS.
- **VI. No unsupported claims**: the catalogue labels its per-alias answer "likely", and the CLI's own resolution at send
  time (recorded per cell) is authoritative. PASS.
- **VII. Provenance and privacy**: each cell records the answering model; nothing reads credentials or settings. PASS.

Post-design re-check: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/3909-mg-3909-factory-model-alias/
├── spec.md
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/
│   ├── arm-and-run.md        # model alias in the arm, model-resolved.json, boundary, consent
│   └── factory-models.md     # the no-send catalogue command
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/ai/claude_cli.h        # CliInvocation.allowModelAlias, CliExpectations.modelAlias, isCliModelAlias
src/ai/provider/claude_cli_args.cpp        # accept the 3 aliases only with allowModelAlias
src/ai/provider/claude_cli_stream.cpp      # alias family + in-cell consistency check
include/midigenesis/ai/factory.h           # Arm.modelAlias, model codes, catalogue API, boundary helpers
src/ai/factory/factory_spec.cpp            # parseArm accepts aliases (cli), pins model_alias
src/ai/factory/factory_run.cpp             # model-resolved.json, boundary, pause, consent acceptance, record fields
src/ai/factory/factory_models.cpp          # NEW: bounded package scan, version, likely aliases
src/qt/claude_cli_provider.cpp             # pass alias opt-in through config
include/midigenesis/qt/claude_cli.h        # ClaudeCodeCliConfig.allowModelAlias
src/qt/factory_cli_route.cpp               # factory route opts in
src/cli/factory_batch_cli.cpp              # `factory models`, plan line "model: alias: opus"
src/cli_ws/factory_host.cpp                # pass the fake's fixture-sequence variables
src/ai/CMakeLists.txt (or the core source list)  # add factory_models.cpp
tests/tools/fake_claude_cli.cpp            # FAKE_CLAUDE_FIXTURE_SEQ (test fake only)
tests/fixtures/claude_cli/success_opus56.jsonl, success_sonnet56.jsonl
tests/core_standalone/factory_model_alias_check.cpp   # NEW core.factory_model_alias
tests/cli/factory/test_factory_model_alias.cpp         # NEW cli.factory_model_alias
```

**Structure Decision**: extend the existing factory and CLI-provider modules in place; the catalogue scan is a new
Qt-free file beside the other factory sources.

## Complexity Tracking

No constitution violations.
