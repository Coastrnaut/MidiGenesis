# Implementation Plan: a lowered limit holds at once (MG-4354)

**Branch**: `feat/mg-4354-limits-hold-at-once` | **Date**: 2026-12-23 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4354-mg-4354-changed-limits-reach-the-running-connection/spec.md`

## Summary

The budget layer of a connection asks for the person's limits before each request instead of keeping a copy. One function of the window reads them (parameters page, Models panel,
Provider studio; the stricter of each) and every way of the studio uses it. The consent layer gives up its own request count where such a source exists. The Create page and the AI verbs
get a count that belongs to the window, as Compose and the composer's session have since MG-4280 and MG-4287. The remaining settings (cache, timeout, effort) become part of what
decides whether a kept connection is still the right one. The cost table shows the same limits beside the record.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets), Qt 6

**Primary Dependencies**: none new

**Storage**: none new. Settings and the song's cost record keep their form; no limit is written into the record

**Testing**: CTest: core budget tests (Qt-free), tests/qt/test_consent_gate.cpp, tests/qt/test_provider_parameters.cpp, a new tests/gui/test_mg4354_limits_at_once.cpp (the studio window
without a screen, support file tests/support/studio_accounts.h), tests/gui/test_cost_token_panel.cpp, tests/gui/test_provider_parameters_panel.cpp

**Target Platform**: Windows x64 (record), Linux and macOS (development)

**Project Type**: desktop studio over a Qt-free core

**Performance Goals**: one reading of the settings per request; a request takes seconds, the reading well under 50 ms

**Constraints**: mg_core stays Qt-free (the source is an ordinary function); no sent text changes; consent sentences unchanged; automatic repeats stay 0; the command line keeps its behaviour
byte for byte because it gives no source

**Scale/Scope**: about 10 source files, 5 test files, 1 guide page

## Constitution Check

- II, offline core: the live source is a plain function in the core. PASS.
- III, safe integrations: limits hold earlier than before; no resend, no silent switch. PASS.
- V, honest verification: a stand-in counts the requests; no provider is called. PASS.
- VI, backward compatibility: settings, record and command line keep their form. PASS.
- VII, privacy: limits and counts only; no text and no account in a message. PASS.
- Studio 2.0: the reservation before each request stays; a refused reservation still sends nothing. PASS.

Checked again after the design: no change.

## Project Structure

### Documentation (this feature)

```text
specs/4354-mg-4354-changed-limits-reach-the-running-connection/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md
├── contracts/limits-at-once.md
└── checklists/requirements.md, spending.md
```

### Source Code (repository root)

```text
include/midigenesis/ai/budget.h, src/ai/keys/budget.cpp   a source of limits read before each request; a count shared with the window
include/midigenesis/qt/provider_factory.h, src/qt/provider_factory.cpp   both handed through the chain options
src/qt/provider_factory.cpp                                the consent check gets no limits of its own where a source exists
src/gui/mainwindow.cpp, mainwindow.h                      the one function that reads all limits; Compose and the composer's session use it
src/gui/ai_connection.cpp, ai_connection.h                window counts for the Create page and the AI verbs; the comparison of a kept connection
include/midigenesis/qt/provider_parameters.h, src/qt/provider_parameters.cpp   the refusal and the notices about changed limits
src/gui/provider_parameters_panel.cpp                     the message
src/gui/cost_token_panel.cpp, cost_token_panel.h, src/gui/studio_shell.cpp   the limits beside the record
docs/guides/ai-composer.md                                the parameters, "Cost and token view"
```

**Structure Decision**: the rule lives in the budget layer, which every way already passes. No page checks a limit for itself; Compose's own request check in `mainwindow.cpp:2235-2239` goes.

## Complexity Tracking

None.
