# Implementation Plan: A consent counts only for the text the person saw (MG-4437)

**Branch**: `feat/mg-4436-4438-shown-offline` | **Date**: 2026-12-23 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4437-mg-4437-ai-verb-consent-is-compared-with-its-text/spec.md`

## Summary

The text of the AI verbs question moves, word for word, into the route that also checks the consent. The route stores a fingerprint of it and compares.
For provider consents the number stays; a stored yes without a number always means number 1, and a test holds each text beside its number.

## Technical Context

**Language/Version**: C++20; Qt 6 only in the window

**Primary Dependencies**: none added

**Storage**: `claude-api/projects/<song>/consent.json` gets one field; `consent-store.json` stays byte for byte the same

**Testing**: `core.api_verb_route`, `test_api_verb_route` (window, scripted provider), `test_consent_dialog`, `backlog.r8_257.ac01`

**Target Platform**: Windows x64 is of record; Linux and macOS share the code

**Project Type**: desktop program and command line

**Performance Goals**: none; one more fingerprint per send

**Constraints**: no wording changes; the core stays free of Qt

**Scale/Scope**: one route, one store, two windows, one guide

## Constitution Check

*GATE: checked before Phase 0 and again after Phase 1.*

- II, Qt-free core: the text is built in the core without Qt. PASS
- III, consent before a remote provider: stricter; an old yes no longer covers a new text. PASS
- V, honest verification: scripted provider, marked as mock. PASS
- VII, privacy: the fingerprint holds no text of the song; the song's name is not part of it. PASS

## Project Structure

### Documentation (this feature)

```text
specs/4437-mg-4437-ai-verb-consent-is-compared-with-its-text/
├── plan.md  research.md  data-model.md  quickstart.md
├── contracts/consent.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/ai/api_verb_route.h         the text of the question
src/ai/api_verb_route.cpp                       text, fingerprint, stored and compared
src/gui/api_verb_transport.cpp                  the window takes the text from there
include/midigenesis/workspace/consent_store.h   number 1 for a yes without a number
src/workspace/consent_store.cpp, src/qt/consent.cpp
docs/guides/privacy-security.md                 one sentence
tests/ai/budget/api_verb_route_check.cpp, tests/gui/test_api_verb_route.cpp
tests/gui/test_consent_dialog.cpp, tests/core_standalone/mg2530_consent_rights_check.cpp
```

**Structure Decision**: one text in one place, as MG-4374 did for Claude Code.

## Complexity Tracking

None.
