# Implementation Plan: Files that guard money or an approval are never guessed

**Branch**: `feat/mg-4833-guard-files-3` | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4833-mg-4833-guard-files/spec.md`

## Summary

One small reader in mg_core tells four states apart: never there, readable, unreadable, gone. Each user of it names the other records
that show an earlier use and what is wrong with a text. The Claude Code settings, the Claude API's cost record and the files of a song
batch use it: they refuse before anything is sent, and go on only after a recorded decision. A send through the Claude API looks at every
cost record of MG-4716 (this song's, the other songs', the shared one) under the lock of the cost limit. A cost record also counts any
amount that a damaged line still names. A record that lacks a recorded call is damaged. A batch also reads the start lines of `events.log`, and
knows from `runner.epoch` and the attempt folders when the log is lost.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Apple Clang)

**Primary Dependencies**: mg_core (JSON reader, durable append, named process lock); Qt 6 Widgets for the button and the question

**Storage**: the guarded files keep their formats; new beside them `<file>.decisions.jsonl` (`mg.guard_decision/1`) and
`<file>.unreadable-N`

**Testing**: CTest `core.guard_file`, `core.factory_drills`, `core.budget_journal_faults`, `core.api_verb_route`; QtTest offscreen
`test_claude_cli_settings_unreadable`, `test_mg4793_unreadable_cli_route`, `test_send_rights`; scripted providers and the stand-in for
the claude program only

**Target Platform**: Windows x64; Linux and macOS as development platforms (no platform code)

**Project Type**: desktop application with a command line

**Performance Goals**: one read of each cost record and each list of calls for each send; the start lines of a batch are read again only when
`events.log` changed; none while a song plays

**Constraints**: offline default; no resend by itself; no silent switch to another AI; mg_core stays free of Qt

**Scale/Scope**: 1 new pair of files in mg_core, 3 users, 6 tests extended or new

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

| Principle | Result |
|---|---|
| I. Native toolchains | Pass: no platform code |
| II. Local-first, deterministic core | Pass: the reader is in mg_core, without Qt or network |
| III. Modular engines, safe integrations | Pass: only more refusals; the person decides |
| IV. Verified MIDI correctness | Pass: no musical data |
| V. Proportionate, honest verification | Pass: one plant for each guarded rule |
| VI. No unsupported claims | Pass |
| VII. Privacy | Pass: a decision holds a file name, a reason and amounts, no song text and no key |

After design: unchanged, no violation.

## Project Structure

### Documentation (this feature)

```text
specs/4833-mg-4833-guard-files/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md
├── contracts/guard-file.md
└── checklists/requirements.md, money-guard.md
```

### Source Code (repository root)

```text
include/midigenesis/core/guard_file.h, src/core/guard_file.cpp            the shared reader, the kept file, the decision
include/midigenesis/ai/budget_journal.h, src/ai/budget_journal.cpp        damaged amounts; lookAtJournal
include/midigenesis/ai/api_verb_route.h, src/ai/api_verb_route.cpp        the look at every cost record; one new record after a decision
src/gui/api_verb_transport.h, src/gui/api_verb_transport.cpp              the question before the consent
include/midigenesis/qt/cli_studio_route.h, src/qt/cli_studio_route.cpp    the settings file that is gone; new settings
src/gui/cli_route_settings_panel.h, src/gui/cli_route_settings_panel.cpp  the button "Start with new settings"
src/ai/factory/factory_guards.cpp, factory_run.cpp, factory_cells.cpp, factory_watch.cpp, src/cli/factory_batch_cli.cpp   the batch
tests/core_standalone/guard_file_check.cpp, factory_drills_check.cpp
tests/ai/budget/budget_journal_check.cpp, api_verb_route_check.cpp
tests/qt/test_claude_cli_settings_unreadable.cpp, tests/gui/test_mg4793_unreadable_cli_route.cpp, tests/gui/test_send_rights.cpp
```

**Structure Decision**: the reader is in mg_core because the batch and the API route are free of Qt. What counts as an earlier use stays
with each user, because only it knows its other records.

## Complexity Tracking

No violation to justify.
