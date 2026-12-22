# Implementation Plan: CLI config folder pass-through (MG-3911)

**Branch**: `feat/factory-reset-and-config-dir` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/3911-mg-3911-cli-config-dir/spec.md`

## Summary

`CLAUDE_CONFIG_DIR` joins the list of variables passed to Claude Code. The factory reads the variable of its own process,
records its path in the consent and in each attempt, and compares both as text wherever the consent is checked.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: none new

**Storage**: `consent.json` and attempt `record.json` gain `claude_config_dir`, only when the variable is set

**Testing**: CTest: `core.factory_config_dir` (rules, planted route), `cli.factory_config_dir` (midigenesis_ws with the fake
Claude program), the environment list test and the usage reader test; the existing tests unchanged

**Target Platform**: Windows x64 (primary), Linux x64, macOS arm64

**Project Type**: command-line tool over a core library

**Performance Goals**: none

**Constraints**: the folder is never opened, listed, created or checked; the start check comes before any program starts; no change without the variable

**Scale/Scope**: one list entry, four small functions, their call sites, two tests, one docs section

## Constitution Check

| Principle | Result |
|-----------|--------|
| I Native toolchains | Pass: the existing environment seam |
| II Local-first, deterministic core | Pass: Qt-free; tests set the variable of their own process |
| III Safe optional integrations | Pass: consent names the account folder; no silent switch |
| IV MIDI correctness | Not touched |
| V Proportionate verification | Pass: planted faults for each rule |
| VI Honest claims | Pass: a real second login is not claimed as tested |
| VII Privacy | Pass: path only; nothing in the folder is read or logged |

Checked again after the design below: no change.

## Project Structure

### Documentation (this feature)

```text
specs/3911-mg-3911-cli-config-dir/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/config-dir.md
└── tasks.md
```

### Source Code (repository root)

```text
src/ai/provider/claude_cli_args.cpp      # the list entry
include/midigenesis/ai/factory.h         # the folder functions
src/ai/factory/factory_run.cpp           # record at consent, check at start, before sends and after a wait
src/ai/factory/factory_interleave.cpp    # check every run before the first send
src/cli/factory_batch_cli.cpp            # consent output, check before --detach
docs/cli/README.md
tests/core_standalone/factory_config_dir_check.cpp
tests/cli/factory/test_factory_config_dir.cpp
tests/qt/test_claude_cli_flags.cpp, tests/qt/test_claude_cli_usage_reader.cpp
tests/core/CMakeLists.txt, tests/cli/CMakeLists.txt
```

**Structure Decision**: extend the consent code of the runner; no new module.

## Complexity Tracking

No violations.
