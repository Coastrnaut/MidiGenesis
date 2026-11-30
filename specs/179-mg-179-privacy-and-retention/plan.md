# Implementation Plan: MG-179 Privacy and retention

**Branch**: `main` (spec dir `179-mg-179-privacy-and-retention`) | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/179-mg-179-privacy-and-retention/spec.md`

## Summary

Core (`include/midigenesis/ai/privacy.h`, `src/ai/privacy.cpp`, Qt-free):
`PrivacyPolicy`, `RedactionReport`, `redactText()` (paths, e-mails, key-like secrets, listed secrets,
listed personal terms; idempotent; musical slashes untouched), `minimalScoreContext()` (musical facts
only; title/track names/metadata withheld unless the policy shares them; capped with a marker),
`sanitizeRequest()` (system + turns redacted and capped; tool descriptions/schemas redacted, not
truncated), `PrivacyFilteredProvider` (decorator so no request bypasses redaction) and
`retentionDisclosure()` (Claude facts with source URL and check date; local; remote compatible;
offline).

Qt service layer:
- `llm.h`: `buildChatCompletionsBody()` factored out of `OpenAiCompatibleProvider::send` so the
  preview uses the same builder as the real request (Claude already has `buildMessagesBody`).
- `include/midigenesis/qt/payload.h` / `src/qt/payload.cpp`: `defaultPrivacyPolicy()` (adds the Windows
  user and computer names), `PayloadPreview`, `previewClaudePayload()`, `previewCompatiblePayload()`
  (policy decision, destination or "this computer", header names with `[REDACTED]` credentials, exact
  body, redaction report, retention disclosure; credentials are never read for a preview).
- `include/midigenesis/qt/transcripts.h` / `src/qt/transcripts.cpp`: `TranscriptStore` (off by default,
  1..365 days, redacted JSON per session, purge, delete session/all, safe session ids).
- Threat T10 "Redacted logs and minimised retained payloads" -> implemented.

## Technical Context

**Language/Version**: C++20, MSVC 2022 (/W4 /WX) | **Primary Dependencies**: none new
**Storage**: per-user app data `transcripts/` (only when enabled) | **Testing**: `tests/unit/test_privacy.cpp`, `tests/qt/test_privacy_payload.cpp`, `core.provider_ops` step
**Target Platform**: Windows x64 | **Constraints**: core Qt-free; no network beyond 127.0.0.1 mocks; no telemetry
**Scale/Scope**: 6 new source files, small `llm.cpp` refactor, 2 test suites, threat register, guide

## Constitution Check

| Principle | Check | Status |
|---|---|---|
| II Offline core | redaction/minimisation/disclosure in `mg_core` without Qt or I/O | PASS |
| III Safe integrations | data minimisation mandatory via wrapper; previews never read credentials | PASS |
| V Test-first | red log before `privacy.h` | PASS |
| VI Honest claims | disclosure quotes verified provider facts with date; no legal claims | PASS |
| VII Privacy | personal data stays local; logs/transcripts redacted; retention configurable with deletion | PASS |

Post-design re-check: PASS.

## Project Structure

```text
include/midigenesis/ai/privacy.h, src/ai/privacy.cpp            # NEW core
include/midigenesis/qt/payload.h, src/qt/payload.cpp            # NEW preview
include/midigenesis/qt/transcripts.h, src/qt/transcripts.cpp    # NEW retention store
include/midigenesis/qt/llm.h, src/qt/llm.cpp                    # buildChatCompletionsBody()
tests/unit/test_privacy.cpp, tests/qt/test_privacy_payload.cpp   # NEW
tests/core_standalone/provider_ops_check.cpp                    # + privacy step
docs/security/threat-register.json, threat-model.md, docs/guides/provider-operations.md
```

## Migration

`buildChatCompletionsBody()` reproduces the existing request body exactly (historical local-provider
tests cover the body shape). No stored data exists yet (transcripts are new and off by default).

## Fixtures and oracles

Seeded private strings (Windows path, UNC path, e-mail, user name, computer name, key-like token,
title, track name, metadata value) checked absent in what the mock receives; preview body compared
byte-for-byte with the mock's received body; transcript timestamps injected (`now`) for purge.

## Negative tests

slash chords/meters not redacted; short personal terms ignored; idempotence; truncation marker;
session id traversal (`..\x`) refused; retention 0 writes nothing; unwritable directory -> typed error;
local-only Claude refused (0 connections) and preview reports refusal; source scan for network code.

## Research citations

S072 (API and data retention, verified 2026-11-30), S073 (commercial terms, referenced only as a
link, not quoted), S066 (destination). See research.md.

## Gate

`test_privacy`, `test_privacy_payload`, `core.provider_ops`, plus provider suites (`test_provider_local`,
`test_claude_messages`, `test_local_compatible`, `test_consent`, `test_budget*`, `test_resilience*`),
`governance.threat_model`, `governance.architecture`; Debug/Release; core-only build.

## Complexity Tracking

None.
