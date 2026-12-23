# Implementation Plan: A changed consent text asks again (MG-4374)

**Branch**: `feat/mg-4374-consent-texts` | **Date**: 2026-12-23 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4374-mg-4374-changed-consent-text-asks-again/spec.md`

## Summary

The route already stores the SHA-256 of the accepted text. One helper computes today's fingerprint for a version and a model. A second one says
whether a stored entry still fits the text. `hasConsent` (used by the window and by the provider just before the start) and `facts` (used by
the guard) both ask it. Nothing else changes: no new field, no new file, no new text in the window.

## Technical Context

**Language/Version**: C++20 (MSVC, presets windows-msvc-ninja)

**Primary Dependencies**: Qt Core and the existing SHA-256 function; no new library

**Storage**: the settings file `cli-route.json`, schema unchanged; the field `wording_sha256` has been there since MG-3588

**Testing**: `test_cli_send_preview` (offscreen, the window a person uses) and `test_claude_cli_studio_route` (the send without the window), both
with the stand-in for Claude Code

**Target Platform**: Windows x64 is of record; Linux and macOS build the same code

**Project Type**: desktop program

**Performance Goals**: one hash of about 700 bytes for each check

**Constraints**: the consent text keeps every byte (FR-008)

**Scale/Scope**: one source file, one header line, two test files, one guide sentence

## Constitution Check

*GATE: checked before Phase 0 and again after Phase 1.*

- I and II, native toolchains and Qt-free core: only the Qt part changes. PASS
- III, consent before a remote provider: the rule gets stricter; no connection, fallback or resend is added. PASS
- V, honest verification: the window's own way is tested first, with a planted fault. PASS
- VI, no unsupported claims: the guide says exactly when the question returns. PASS
- VII, privacy: no new data is stored. PASS

## Project Structure

### Documentation (this feature)

```text
specs/4374-mg-4374-changed-consent-text-asks-again/
├── plan.md  research.md  data-model.md  quickstart.md
├── contracts/consent-counts.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
src/qt/cli_studio_route.cpp                    fingerprint helper, the rule in hasConsent and facts, recordConsent uses the helper
include/midigenesis/qt/cli_studio_route.h      the comment of hasConsent
docs/guides/privacy-security.md                Your consent
tests/gui/test_cli_send_preview.cpp            the person's way
tests/qt/test_claude_cli_studio_route.cpp      the send without the window
```

**Structure Decision**: one rule in one place; the window and the guard both use it.

## Complexity Tracking

None.
