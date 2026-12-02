# Implementation Plan: MG-591 Key and account management

**Branch**: `591-mg-591-key-and-account-management` | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/591-mg-591-key-and-account-management/spec.md`

## Summary

Three layers. (1) mg_core: `mg::ai::describeWhatIsSent(PrivacySummaryInput)` generates "what is sent and to whom" from
the actual `PrivacyPolicy` and provider; a Qt-free check compares every statement with `minimalScoreContext` /
`redactText` output. (2) mg_qtsupport: `AiAccountService` replaces (shape check, Credential Manager write, session
secret), tests (injected `KeyTester`, MG-587 seam) and removes the Claude key (CredDeleteW then read-back), updates and
removes the local connection (loopback only; token deleted), and maps provider settings to the summary input.
(3) mg_gui: `AiSettingsPage` (Claude key, local connection with MG-589 detection, privacy summary), opened from an "AI
settings" button next to the MG-590 connection status.

## Technical Context

**Language/Version**: C++20 (MSVC /W4 /WX), Qt 6 Widgets
**Primary Dependencies**: `CredentialStore` / `WindowsCredentialStore` (MG-169), `validateApiKey`, `redactSecrets`,
`registerSessionSecret`, `ProviderSettings` (MG-172), `LocalDetectService` (MG-589), `PrivacyPolicy` /
`retentionDisclosure` (MG-179), `defaultPrivacyPolicy()` (MG-487)
**Storage**: key in Windows Credential Manager only; local connection in provider settings (QSettings group
`providers/`); nothing in the song workspace
**Testing**: `core.privacy_summary` (Qt-free), `test_ai_account` (real Credential Manager with a fake target for
removal, in-memory store otherwise), `test_ai_settings_page` (offscreen, scripted detection runner, temporary INI)
**Target Platform**: Windows x64
**Constraints**: no network in tests; key never in widget text, tooltips, accessible properties, alerts or files
**Scale/Scope**: one page per window

## Constitution Check

| Principle | Status |
|---|---|
| II Offline core | pass: summary generator in mg_core, no Qt/network; opening the page only runs the loopback detection |
| V Test-first | pass: red logs for the three suites |
| VI Honest claims | pass: privacy text generated and checked against the builder; "untested" said when no key check exists |
| VII Privacy | pass: Credential Manager only, read-back after delete, redaction with the key, session secret registration |
| Studio 2.0 human control | pass: every change by an explicit button; detected model applied only on confirm |

Post-design re-check: no violations.

## Design

See [research.md](research.md), [data-model.md](data-model.md), [contracts/ai-account.md](contracts/ai-account.md).

- Removal: `store->remove(target)`; then `store->read(target)`; present → `cred.remove_failed`; Ok(true) deleted,
  Ok(false) nothing stored.
- Key test: page runs `account.testKey(tester)` on a worker (`QtConcurrent`), result back on the GUI thread; the
  destructor waits for a running test.
- Entry point: `AiConnectionWiring` adds an "AI settings" tool button (`aiSettingsButton`) beside the status that
  opens a non-modal window holding `AiSettingsPage` (settings file and credential store of the window).

## Project Structure

```text
include/midigenesis/ai/privacy_summary.h, src/ai/privacy_summary.cpp         generator (mg_core)
tests/core_standalone/privacy_summary_check.cpp                              core.privacy_summary
include/midigenesis/qt/ai_account.h, src/qt/ai_account.cpp                    service
tests/qt/test_ai_account.cpp
src/gui/ai_settings_page.{h,cpp}                                             page
tests/gui/test_ai_settings_page.cpp
src/gui/ai_connection_wiring.{h,cpp}                                         "AI settings" button
docs/guides/provider-operations.md; docs/round4/research/mg-591-key-and-account-management.md; S1043
```

## Complexity Tracking

None.
