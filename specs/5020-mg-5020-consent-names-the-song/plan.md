# Implementation Plan: The consent question names the song by its title

**Branch**: `feat/mg-5020-consent-names-the-song` | **Date**: 2026-12-26 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/5020-mg-5020-consent-names-the-song/spec.md`

## Summary

`ApiRouteVerbTransport::askConsent` (`src/gui/api_verb_transport.cpp`) hands the song's title to the question instead of the internal id. The question box shows plain text.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang)

**Primary Dependencies**: none new

**Storage**: none; the consent record is unchanged

**Testing**: CTest; `test_api_verb_route`

**Target Platform**: Windows x64; Linux and macOS build the same code

**Project Type**: desktop application with a Qt-free core

**Performance Goals**: none

**Constraints**: the words of the question stay; `mg_core` isn't touched

**Scale/Scope**: one source file and its test

## Constitution Check

- I Native toolchains: no platform code. Pass.
- II Local-first, Qt-free core: window code only; no connection. Pass.
- III Providers, consent: the consent stays per song id; the title was on this computer already and isn't sent by this feature. Pass.
- IV MIDI: not touched. Pass.
- V Verification: tests with a stand-in and planted faults P1 to P3. Pass.
- VI, VII: no claim about real models; no new data. Pass.
- After the design: unchanged. Pass.

## Project Structure

### Documentation (this feature)

```text
specs/5020-mg-5020-consent-names-the-song/
├── spec.md
├── plan.md
├── research.md
├── data-model.md
├── contracts/consent-question.md
├── quickstart.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
src/gui/api_verb_transport.cpp        the shown name; plain text
src/gui/api_verb_transport.h          shownSongName
tests/gui/test_api_verb_route.cpp     the question's text; titles; new title; equal titles
```

**Structure Decision**: the title is already in the transport (MG-4776), so nothing else needs to change.

## Design

- **Name** (FR-001, FR-002, FR-004): `shownSongName(title, id)` joins white space to single spaces, cuts after 120 characters and adds "...". When nothing is left it returns the id, which is what is shown today.
- **Plain text** (FR-004): `askApiConsentBox` builds the same question box itself and sets the plain text format. Buttons, default button and window title stay.
- **Consent** (FR-003, FR-005): `consentCovers` and `grantConsent` still get the id. The stored hash of the question's words is computed without a name.

## Planted faults

| Plant | Change | Test that turns red |
|---|---|---|
| P1 | the question shows the id, as today | `test_api_verb_route` |
| P2 | the box guesses the text format | `test_api_verb_route` |
| P3 | the title isn't cut and keeps its line breaks | `test_api_verb_route` |

## Order with other branches

Based on the joint branch of MG-4716 and MG-4776 at bf0d54516f, because the title arrives with MG-4776. It joins after them.

## Complexity Tracking

No violations.
