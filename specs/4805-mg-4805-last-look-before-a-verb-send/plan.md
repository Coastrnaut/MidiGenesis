# Implementation Plan: One last look before a paid AI verb is sent

**Branch**: `feat/mg-4802-paid-answers-kept` | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `/specs/4805-mg-4805-last-look-before-a-verb-send/spec.md`

## Summary

A verb request carries the sender's last look. Each transport asks it directly before the request leaves; for the Claude API it is handed on as `StructuredRequest::lastCheck` (MG-4749), which the shared connection asks after the wait for its turn. The AI verb panel answers it with the look that MG-4740 made for Send, plus the person's Cancel. The Claude Code route remembers a Stop from Send to the start.

## Technical Context

**Language/Version**: C++20, Qt 6 Widgets

**Primary Dependencies**: MG-4740 (`stopBeforeSend`), MG-4749 (`lastCheck`, `inWindowThread`); both join first

**Storage**: none new

**Testing**: QtTest offscreen with scripted providers and the stand-in program

**Target Platform**: Windows x64 of record; Linux and macOS development builds

**Project Type**: desktop application

**Performance Goals**: one or two reads of the open song per send

**Constraints**: the request stays byte-identical; the sending thread asks the window and must not block its closing

**Scale/Scope**: four routes files, two panels

## Constitution Check

- III Consent, budget and no silent resend: only refusals are added. Pass.
- I Core free of Qt: the core gets one callback in the request. Pass.
- V Focused verification: planted faults for each gap. Pass.

Re-checked after the design: unchanged.

## Project Structure

### Documentation (this feature)

```text
specs/4805-mg-4805-last-look-before-a-verb-send/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/last-look.md
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/ai/verbs.h, api_verb_route.h ; src/ai/api_verb_route.cpp
include/midigenesis/qt/cli_studio_route.h ; src/qt/cli_studio_route.cpp
src/gui/ai_verb_transport.h, api_verb_transport.cpp, cli_verb_transport.cpp, cli_send_preview.cpp
src/gui/ai_verb_panel.h/.cpp, brief_editor.h/.cpp
tests/gui/test_mg4805_last_look.cpp
```

**Structure Decision**: existing files, one new test.

## Complexity Tracking

None.
