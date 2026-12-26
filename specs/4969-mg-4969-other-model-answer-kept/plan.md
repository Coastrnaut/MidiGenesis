# Implementation Plan: A paid answer of another model is kept

**Branch**: `feat/mg-4802-paid-answers-kept` | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `/specs/4969-mg-4969-other-model-answer-kept/spec.md`

## Summary

The layer that refuses an answer of another model drops its text today. It now hands the text on in the field that already carries refused text, and marks the refusal as one that came after an answer. Each of the five callers puts it into the place it already has for refused or kept answers.

## Technical Context

**Language/Version**: C++20; Qt 6 only in the window parts

**Primary Dependencies**: `RecordingProvider`, `ContextActionService`, `SongSessionPlanner`, `PlanAnswers`, `ApiVerbRoute`, `RunProviderGate`

**Storage**: the song project (`answer.refused` records, refused plan drafts) and the folder of kept plans; no new kind of data

**Testing**: core check programs and offscreen window tests; stand-ins for the provider, own temporary folders

**Target Platform**: Windows x64 of record; Linux and macOS development builds

**Project Type**: desktop program

**Performance Goals**: none; one more record for a refused answer

**Constraints**: requests byte-identical; the stop of later requests unchanged; no words of an answer in `answer.refused`

**Scale/Scope**: nine source files, eight test files, one guide paragraph

## Constitution Check

- I Native toolchains: standard C++ and Qt only. Pass.
- II Local-first, offline, deterministic core: no new connection; the core part is free of Qt. Pass.
- V Proportionate, honest verification: a test for each way and a planted fault for each part. Pass.
- Studio 2.0 durable composition: a paid answer is stored before it is shown; nothing is proposed or resent by itself. Pass.

Re-checked after the design: unchanged.

## Project Structure

### Documentation (this feature)

```text
specs/4969-mg-4969-other-model-answer-kept/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/texts.md
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/ai/audit.h, src/ai/consent/audit.cpp     # the text is handed on; answeredByOtherModel
src/ai/api_verb_route.cpp                                    # booked as charged
include/midigenesis/orchestration/contextual_actions.h/.cpp  # the answer's notes in the refused record
src/orchestration/llm_song_plan.cpp                          # refused plan
src/gui/ai_connection.cpp                                    # contextual action
src/gui/ai_song_flow.cpp                                     # what is said about the refused plan
src/gui/kept_plans.cpp                                       # Compose
src/gui/composer_session.cpp                                 # AI session
docs/guides/ai-composer.md
tests/core_standalone/r6_pin_model_check.cpp
tests/core_standalone/refused_answer_check.cpp
tests/gui/test_mg4131_tuned_answers.cpp
tests/gui/test_mg4802_paid_plan_kept.cpp
tests/gui/test_mg4806_ai_plan_in_history.cpp
tests/gui/test_composer_session.cpp
tests/ai/budget/api_verb_route_check.cpp
tests/gui/test_served_model_text.cpp
tests/qt/CMakeLists.txt, tests/ai_actions.cmake
```

**Structure Decision**: existing files only.

## Complexity Tracking

None.
