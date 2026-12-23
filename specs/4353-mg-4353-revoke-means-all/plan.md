# Implementation Plan: Revoke withdraws every consent, and a new yes works again (MG-4353)

**Branch**: `spec/next-consent` | **Date**: 2026-12-23 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4353-mg-4353-revoke-means-all/spec.md`

## Summary

The three buttons write one withdrawal (MG-4365), say what happened, and stop what runs. After a withdrawal the studio's connection drops its kept
chains, so a new yes builds a new one that goes on with the old counts. The two buttons for an open paid batch ask before they contact the provider.

## Technical Context

**Language/Version**: C++20; Qt 6 in the window

**Primary Dependencies**: none added

**Storage**: that of MG-4365; old entries in `consent-store.json`, `cli-route.json` and `claude-api/projects/*/consent.json` are cleared as well

**Testing**: one new window test `tests/gui/test_mg4353_revoke.cpp`, as named tests `backlog.mg_4353.*`; the consent tests of `tests/qt`

**Target Platform**: Windows x64 is of record; Linux and macOS share the code

**Project Type**: desktop program and command line

**Performance Goals**: a withdrawal answers within the store's lock wait (5 s) at worst, as today

**Constraints**: no changed consent words; nothing is resent; no provider in tests

**Scale/Scope**: one store facade, one connection, two panels, one route, two guides

## Constitution Check

*GATE: checked before Phase 0 and again after Phase 1.*

- II, offline and Qt-free core: the withdrawal is in the core; the window only calls it. PASS
- III, consent before a provider, no silent switch: stricter. PASS
- V, honest verification: scripted providers, marked as mock. PASS
- VII, privacy: messages hold no key, account or path. PASS
- Studio 2.0, no resend, paid answers kept: stopped requests are never resent; an open batch stays reachable. PASS

## Project Structure

### Documentation (this feature)

```text
specs/4353-mg-4353-revoke-means-all/
├── plan.md  research.md  data-model.md  quickstart.md
├── contracts/revoke-messages.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/qt/consent.h, src/qt/consent.cpp      revoke and revokeAll return a result; listener after all others; atomic flag
src/qt/cli_studio_route.cpp                               a withdrawal stops the running program, as Offline does
src/gui/provider_studio.cpp, .h                           message line; Revoke all covers every way; batch buttons ask first
src/gui/cli_route_settings_panel.cpp                      the same messages
src/gui/ai_connection.cpp, .h                             drops kept chains and the verbs session; the new chain takes the old counts
docs/guides/privacy-security.md, docs/guides/ai-composer.md
tests/gui/test_mg4353_revoke.cpp, tests/qt/test_consent.cpp, tests/qt/test_consent_gate.cpp, tests/qt/test_claude_cli_studio_route.cpp
```

**Structure Decision**: the Provider studio asks the window's AI wiring for the Claude Code route; it does not learn the files of the other ways. New
texts and the new line need the window's lists (names, translations, inventory) renewed in the same change.

**Order**: after MG-4365, before MG-4337.

## Complexity Tracking

None.
