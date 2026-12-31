# Implementation Plan: The answer to a paid revision request is kept

**Branch**: `feat/mg-4956-revision-reply` | **Date**: 2026-12-26 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4956-mg-4956-revision-panel-keeps-reply/spec.md`

## Summary

The background step that sends a revision request also stores the outcome, through a store connection of its own that it gets before the
send. The panel only shows what was stored. While a request runs, its number is in a small list of the program, so that no second panel sends
it again. The variant panel lets go of the offline generator when it closes and still waits for a provider's.

No provider is connected to these panels today, and nobody may connect one before this repair is on main.

## Technical Context

**Language/Version**: C++20, Qt 6 Widgets

**Primary Dependencies**: the song's SQLite store, Qt Concurrent, Qt Test

**Storage**: the existing revision records in the song; no new record or field

**Testing**: Qt Test, offscreen, with a stand-in provider that waits until the test lets it answer, on song files in a temporary folder

**Target Platform**: Windows x64 first; Linux and macOS build the same tests

**Project Type**: desktop application

**Performance Goals**: the variant panel is gone within 1 second while the offline generator works

**Constraints**: no real provider; the store is used by one thread per connection; `mg_core` stays free of Qt

**Scale/Scope**: 7 source files, 1 new test

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

| Rule | Result |
|---|---|
| Core stays free of Qt | Pass: only `src/gui` changes |
| Offline by default, no silent fallback, no automatic resend | Pass: no provider is connected; a running request can't be sent twice |
| A send is recorded before it starts, its outcome after it | Pass: unchanged order, one outcome |
| Tooling is C++ and CMake | Pass |
| A test and a planted fault for each acceptance point | Pass: see quickstart.md |

Re-check after design: unchanged.

## Project Structure

### Documentation (this feature)

```text
specs/4956-mg-4956-revision-panel-keeps-reply/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md
├── contracts/sender.md
├── checklists/requirements.md, checklists/reply.md
└── tasks.md
```

### Source Code (repository root)

```text
src/gui/     revision_request_panel (stores in the background), compare_dock and studio_shell (hand over the store connection),
             variant_generation_panel (closing)
tests/gui/   test_revision_reply_kept.cpp (new)
```

**Structure Decision**: the core's one function that ends a request stays the only writer of outcomes.

## Complexity Tracking

No violations.
