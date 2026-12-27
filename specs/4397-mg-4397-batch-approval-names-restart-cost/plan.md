# Implementation Plan: The approval of a batch names what a restart costs (MG-4397)

**Branch**: `feat/mg-4374-consent-texts` | **Date**: 2026-12-23 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4397-mg-4397-batch-approval-names-restart-cost/spec.md`

## Summary

One constant in the factory's header holds the text. The two windows show it with the plan; five outputs of the command line and the help print it.
The runner, the plan, the requests and the approval file are not touched.

## Technical Context

**Language/Version**: C++20 (MSVC, presets windows-msvc-ninja)

**Primary Dependencies**: none added

**Storage**: unchanged; `run.json`, `consent.json` and `cells/NNN/request.txt` keep every byte

**Testing**: `cli.factory_ask` (the command line, test route), `test_factory_ask` and `test_factory_panel` (both windows, offscreen, test route and
the stand-in for Claude Code)

**Target Platform**: Windows x64 is of record; Linux and macOS build the same code

**Project Type**: desktop program and command line

**Performance Goals**: none; a text

**Constraints**: lines that other programs read stay as they are (FR-008); running batches go on

**Scale/Scope**: one header line, three source files, three tests, three guides

## Constitution Check

*GATE: checked before Phase 0 and again after Phase 1.*

- I and II, native toolchains and Qt-free core: the text stands in the Qt-free part, the windows read it. PASS
- III, consent before a remote provider: the approval says more; no connection, fallback or resend is added. PASS
- V, honest verification: the program's behaviour is tested for six states, then the text in each place, with planted faults. PASS
- VI, no unsupported claims: "nothing is resent" is removed where it could mislead. PASS
- VII, privacy: no new data. PASS

## Project Structure

### Documentation (this feature)

```text
specs/4397-mg-4397-batch-approval-names-restart-cost/
├── plan.md  research.md  data-model.md  quickstart.md
├── contracts/approval-text.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/ai/factory.h      the constant with the text
src/cli/factory_batch_cli.cpp         ask, plan, run --dry-run, interleave --dry-run, consent, help
src/gui/factory_ask_view.cpp          the plan of "Make a batch of songs"
src/gui/factory_run_page.cpp          the plan of the tab Song factory; the label wraps
docs/cli/README.md                    section Song factory
docs/guides/ai-composer.md            batches
docs/guides/privacy-security.md       Batches
tests/cli/factory_ask.cmake           the command line
tests/gui/test_factory_ask.cpp        the window
tests/gui/test_factory_panel.cpp      the tab
```

**Structure Decision**: one constant next to the runner whose behaviour it describes, read by both programs.

## Complexity Tracking

None.
