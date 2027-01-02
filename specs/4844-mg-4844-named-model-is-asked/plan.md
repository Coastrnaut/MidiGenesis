# Implementation Plan: The model a window names is the model that is asked

**Branch**: `feat/mg-4842-4844-shown-is-true` | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4844-mg-4844-named-model-is-asked/spec.md`

## Summary

The AI action window gets a reader for the connected model of now. At Create it compares that model and profile with the ones it names; on a
difference it takes over the new ones, prepares a new preview and says so. The connection compares again before its consent question and refuses
with `ctx.model_changed`. The Write panel compares the AI it names now with the one its request was prepared for.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: Qt 6 Widgets for the windows; mg_core (no Qt) for the reason text of an action

**Storage**: the song workspace; no new kind of record

**Testing**: CTest with Qt Test, offscreen; stand-in models only

**Target Platform**: Windows x64 (of record), Linux x64, macOS arm64

**Project Type**: desktop studio over one core library

**Performance Goals**: none; the comparison reads the stored settings once per press

**Constraints**: request bytes, consent, budget and network paths unchanged; no switch and no second send by itself

**Scale/Scope**: two windows, one connection function; about 250 lines with tests

## Constitution Check

*GATE: passed before Phase 0; checked again after Phase 1 with the same result.*

- **I, II**: C++20; the core gets one word list entry, no Qt.
- **III**: fewer requests, never more; no silent switch: the person presses again for the new recipient. Offline stays the default.
- **IV, V**: no change to locks or commits. Each comparison has a test that turns red without it.
- **VI, VII**: no quality claim, no private text in a message; a message names models only.

No violation; Complexity Tracking is empty.

## Project Structure

```text
specs/4844-mg-4844-named-model-is-asked/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md
├── contracts/named-model.md     # the comparison, the code, the words, the table of windows
├── checklists/
└── tasks.md

src/gui/context_action_dialog.cpp (+ .h)   # setProviderReader, takeOverNewModel
src/gui/context_ai_actions.cpp             # gives the window its reader
src/gui/ai_connection.cpp                  # contextReply compares before its consent question
src/orchestration/contextual_actions.cpp (+ .h)  # kContextModelChanged; its reason is shown
src/gui/brief_editor.cpp                   # confirmSend compares
tests/gui/test_mg4443_actions_reach_the_model.cpp  # the real window: change, press, press again; the connection alone
tests/gui/test_context_ai_actions.cpp      # the window alone: address, switched off, rights question
tests/gui/test_proof_e_gui.cpp             # the Write panel
```

**Structure Decision**: the window asks `ContextAiActions`, which has the connection read the stored settings at each question (`bindContextActions`), so there is no second
way to learn the connected model.

## Phases

1. The connection's comparison and the reason text.
2. The action window.
3. The Write panel.
4. Tests, planted faults, the list of windows.
