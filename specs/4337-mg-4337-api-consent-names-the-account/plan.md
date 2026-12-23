# Implementation Plan: The consent for the Claude API names the account and ends with it (MG-4337)

**Branch**: `spec/next-consent` | **Date**: 2026-12-23 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4337-mg-4337-api-consent-names-the-account/spec.md`

## Summary

The question shows the name of the chosen account. The song's consent keeps a salted sum of name and key. At each send the route reads the account
once, compares it, and only that key can go out. As the default until the owner answers, "Always allow" for the Claude API follows the same rule.

## Technical Context

**Language/Version**: C++20; Qt 6 in the window

**Primary Dependencies**: none added; the SHA-256 of the core

**Storage**: two fields in the consent file of a song and in a stored grant for the Claude API

**Testing**: `tests/ai/budget/api_verb_route_check.cpp` for the rule; a window test `tests/gui/test_mg4337_account_consent.cpp` that uses the settings
page; named tests `backlog.mg_4337.*`

**Target Platform**: Windows x64 is of record; Linux and macOS share the code

**Project Type**: desktop program

**Performance Goals**: none; one sum per send

**Constraints**: no other changed word in the questions; no name in stored files; made-up keys only

**Scale/Scope**: one route, one connection, the general consent, the change of accounts after a rejected key, one guide

## Constitution Check

*GATE: checked before Phase 0 and again after Phase 1.*

- II, offline and Qt-free core: the rule is in `src/ai`; the account comes in as a function. PASS
- III, consent, no silent switch of the paying account: stricter. PASS
- V, honest verification: scripted provider, marked as mock. PASS
- VII, privacy and keys: a salted sum only; the key is wiped after the send. PASS
- Older consent files stay readable; the person is asked once more. PASS

## Project Structure

### Documentation (this feature)

```text
specs/4337-mg-4337-api-consent-names-the-account/
├── plan.md  research.md  data-model.md  quickstart.md
├── contracts/account-in-consent.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/ai/api_verb_route.h, src/ai/api_verb_route.cpp    account of a send, the two fields, account_changed
src/gui/ai_connection.cpp, src/gui/panels.cpp, src/gui/panels.h       name and key of the chosen account; the key source of the verbs chain
include/midigenesis/workspace/consent_store.h, src/workspace/consent_store.cpp    the two fields in a grant (story 4)
include/midigenesis/qt/consent.h, src/qt/consent.cpp                  the account line and the check (story 4)
src/qt/claude_connect_service.cpp, src/ai/keys/keyfile.cpp            the connected account; no change to an account without consent (story 4)
docs/guides/privacy-security.md
tests/ai/budget/api_verb_route_check.cpp, tests/gui/test_mg4337_account_consent.cpp, tests/gui/test_api_verb_route.cpp
```

**Structure Decision**: the route doesn't know key files or the credential store; the window gives it one function "account now".

**Order**: after MG-4365 and MG-4353, which change the same check.

## Complexity Tracking

None.
