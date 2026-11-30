# Implementation Plan: MG-171 Network consent

**Branch**: `main` (spec dir `171-mg-171-network-consent`) | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/171-mg-171-network-consent/spec.md`

## Summary

Service layer (`include/midigenesis/qt/consent.h`, `src/qt/consent.cpp`): `ConsentRequest`,
`ConsentScope {None, Session, Persistent}`, `ConsentStore` (session map in memory, persistent grants
in per-user QSettings under `consent/<sha256-prefix>` holding only the identity string, revocation
listeners), `ConsentGatedProvider` (MG-167 decorator: refuses `consent_required` when the inner
provider requires consent and no grant exists; enforces consented token and per-session request
limits; on revocation cancels the inner provider and refuses all later sends with `consent.revoked`),
and `ProviderWorkQueue` (sequential queue; queued work re-checks consent before starting). GUI
(`src/gui/consentdialog.{h,cpp}`): `ConsentDialog` showing the request summary with "this session" /
"always" choices and "Do not allow" as default, plus `requestConsent()` that records only an
affirmative choice. Threat T09 mitigation 2 flips to implemented.

## Technical Context

**Language/Version**: C++20, MSVC 2022 (/W4 /WX) | **Primary Dependencies**: Qt 6 Core (QSettings, QCryptographicHash), Widgets (dialog)
**Storage**: per-user QSettings (`consent/*`) | **Testing**: `tests/qt/test_consent.cpp` (127.0.0.1 servers, fake key), `tests/gui/test_consent_dialog.cpp` (offscreen)
**Target Platform**: Windows x64 | **Constraints**: no real network, consent enforced below the UI, core untouched
**Scale/Scope**: 4 new source files, 2 new test suites, threat register, docs

## Constitution Check

| Principle | Check | Status |
|---|---|---|
| II Offline core | consent lives in mg_qtsupport; core untouched | PASS |
| III Safe integrations | no remote call without explicit, scoped, revocable consent | PASS |
| V Test-first | red phase first | PASS |
| VII Privacy | consent records hold no secrets/prompt text; data categories disclosed | PASS |

Post-design re-check: PASS.

## Project Structure

```text
include/midigenesis/qt/consent.h      # NEW
src/qt/consent.cpp                    # NEW
src/gui/consentdialog.h/.cpp          # NEW
tests/qt/test_consent.cpp             # NEW
tests/gui/test_consent_dialog.cpp     # NEW
docs/security/threat-register.json, docs/security/threat-model.md, docs/security.md
```

## Migration

None (new settings group `consent/`).

## Fixtures and oracles

Stand-in provider: `tests/support/mock_http_server.h` (silent mode for the in-flight request);
fake key; data-category oracle from FR-007; revocation timing bound from SC-002.

## Negative tests

no grant -> zero connections; session grant lost in a new store; other model/destination not covered;
limit exceeded (tokens, request count) with exact connection counts; revoke during flight; Deny/Esc
grant nothing; local providers not gated; remote-shaped mock gated.

## Research citations

S072 (API data retention: disclosure belongs in consent/privacy text; restated by MG-292), S076 (MCP
security: show exactly what happens and get consent), S066 (destination host).

## Gate

`test_consent`, `test_consent_dialog`, historical suites, `accessibilitySmoke`, native Debug/Release and
core gates; `governance.threat_model` clean with T09 updated.

## Complexity Tracking

None.
