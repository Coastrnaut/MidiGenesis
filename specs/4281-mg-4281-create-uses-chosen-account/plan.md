# Implementation Plan: The Create page uses the Claude account the person chose

**Branch**: `fix/mg-4280-4281-cost` | **Date**: 2026-12-23 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `/specs/4281-mg-4281-create-uses-chosen-account/spec.md`

## Summary

The Models panel owns the key file, its accounts and the person's choice. It now answers two questions for the Create page's
connection: "why can the chosen account not be used?" and "what is the chosen account's key right now?". The connection asks
the first before it hands out a provider and gives the second to the provider as its key source. Connecting with a pasted key
makes the Credential Manager key the choice.

## Technical Context

**Language/Version**: C++20, MSVC of record; Clang and GCC on the development platforms

**Primary Dependencies**: Qt 6 (Widgets, Core), the account pool and the selection rule of the key-file amendment
(MG-169, MG-172), the Create page's connection (MG-586, MG-833, MG-3655)

**Storage**: existing provider settings (key file path, chosen e-mail address or the Credential Manager token); no new field

**Testing**: CTest, Qt Test offscreen, invented keys made at run time, MOCK adapter behind the real chain

**Target Platform**: Windows x64; Linux and macOS build the same code

**Project Type**: desktop app with a Qt-free core

**Performance Goals**: none; no file is read at a request

**Constraints**: the key is read at every send, on the job's thread; no key in any message, log or test output

**Scale/Scope**: `ModelManager` (3 small functions), `StudioAiConnection` (build and the kept API session), the connect step

## Constitution Check

| Principle | Result |
|---|---|
| II. Offline core | Pass: no core change |
| III. Safe integrations: secure credentials, no hidden fallback, no automatic switch | Pass: this change removes a hidden choice of another key; nothing is sent again |
| V. Honest verification | Pass: red test first, planted faults, results only from logs |
| VII. Privacy | Pass: messages name the e-mail address and the file name, never a key or a full path |

Checked again after the design: no change. No violation to justify.

## Project Structure

### Documentation (this feature)

```text
specs/4281-mg-4281-create-uses-chosen-account/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/chosen-account.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
src/gui/panels.h, panels.cpp            the chosen account: problem, key source, re-read after a settings change
src/gui/ai_connection.cpp               build() and the kept API session ask the Models panel
src/qt/claude_connect_service.cpp       a pasted key becomes the choice when a key file or an account was chosen
tests/gui/test_mg4281_create_account.cpp   the person's way, invented keys, MOCK
tests/qt/CMakeLists.txt                 named tests backlog.mg_4281.*
```

**Structure Decision**: the choice stays in the Models panel, where Compose already takes it from. The edit in `build()`
keeps away from the line that fix/mg-4227-layer2 changes.

## Complexity Tracking

No violation.
