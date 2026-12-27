# Implementation Plan: Every request follows the person's limits and is entered in the song's cost record, or the cost view says that it is not

**Branch**: `fix/mg-4286-4287-every-page` | **Date**: 2026-12-23 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `/specs/4287-mg-4287-every-send-limited-and-booked/spec.md`

## Summary

The studio window already has one function that gives a request the person's limits, prices and an entry in the song's cost record
(MG-833), and MG-4280 added a count that outlives one run. The part with the song's record becomes a function of its own, and the
Models panel and the Provider studio get it from the window. The connection test and the Composer session start from a kept count,
as Compose does. The cost view gets one sentence about batches.

## Technical Context

**Language/Version**: C++20, MSVC of record; Clang and GCC on the development platforms

**Primary Dependencies**: Qt 6 (Widgets, Core), the provider chain (MG-482), the song's cost record (MG-485, MG-833), the kept count
of MG-4280

**Storage**: the song workspace's existing table of provider attempts; no new field, two new role names

**Testing**: CTest, Qt Test offscreen, invented keys made at run time, MOCK adapter behind the real chain, a database trigger that
refuses new entries

**Target Platform**: Windows x64; Linux and macOS build the same code

**Project Type**: desktop app with a Qt-free core

**Performance Goals**: none; one entry per press of a button

**Constraints**: the entry is written on the thread that sends, over a connection of its own; the kept count is only touched while no
run of the same page is active

**Scale/Scope**: `MainWindow` (split of one function, Composer session), `ModelManager` (connection test), `ProviderStudio` (status
check), one sentence in the cost view

## Constitution Check

| Principle | Result |
|---|---|
| II. Offline core | Pass: only window code changes; the core stays free of Qt |
| III. Safe integrations: limits, no hidden resend, no automatic switch | Pass: more requests follow the limits; retries stay off, approvals stay the person's |
| V. Honest verification | Pass: red tests in a commit of their own before the fix, planted faults, results only from logs |
| VII. Privacy | Pass: an entry holds role, provider kind, model, tokens and cost; no text, no key, no address |

Checked again after the design: no change. No violation to justify.

## Project Structure

### Documentation (this feature)

```text
specs/4287-mg-4287-every-send-limited-and-booked/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/limits-and-record.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
src/gui/mainwindow.h, .cpp       the song's record as a function of its own, handed to both panels; the Composer session's kept count
src/gui/panels.h, .cpp           connection test: limits, kept count, entry, what it says when nothing was sent
src/gui/provider_studio.h, .cpp  status check: entry, what it says when it cannot be written
src/gui/cost_token_panel.cpp     the sentence about batches
tests/gui/test_mg4287_every_send_booked.cpp, tests/support/studio_accounts.h, tests/qt/CMakeLists.txt
```

**Structure Decision**: existing files; one new test file. The test window is the one of MG-4286.

## Complexity Tracking

None.
