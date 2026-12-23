# Implementation Plan: A refused brief session offers the plan of the open song

**Branch**: `feat/locks-follow-up` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4045-mg-4045-brief-session-offers-open-plan/spec.md`

## Summary

When a start from a brief is refused for a lock, the session service of the studio looks at the text of the plan panel. If that is the plan of the
open song, it keeps an offer: title, text and the song it was made for. The refusal names the title, and the session page shows a button. The
button goes through the start from the plan panel as it is.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: Qt 6 Widgets (session service and page), mg_core (plan parser, `compileOverSong` of MG-3947)

**Storage**: none

**Testing**: CTest: `test_composer_session` (offscreen, stand-in for the AI)

**Target Platform**: Windows x64, Linux x64, macOS arm64

**Project Type**: desktop application

**Performance Goals**: one more compile of a plan, only after a refusal

**Constraints**: no question and no request before the button is used

**Scale/Scope**: 1 source file with its header, 1 test file

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

- I. Native toolchains: PASS
- II. Offline, deterministic core: the offer contacts nobody; the start asks for consent as before. PASS
- III. Modular engines: only the studio changes; the rule for locks stays in the core. PASS
- IV. MIDI correctness: no note, controller or time is changed. PASS
- V. Proportionate verification: classic and folder, 4 cases without an offer, one planted fault per criterion. PASS
- VI. No unsupported claims: none made. PASS
- VII. Provenance, privacy: the title of the plan is shown on the screen only. PASS

Post-design re-check: PASS.

## Project Structure

### Documentation (this feature)

```text
specs/4045-mg-4045-brief-session-offers-open-plan/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/plan-offer.md
└── tasks.md
```

### Source Code (repository root)

```text
src/gui/composer_session.{h,cpp}        # the offer in the service, the button on the page
tests/gui/test_composer_session.cpp
```

**Structure Decision**: existing files; no new target.

## Complexity Tracking

None.
