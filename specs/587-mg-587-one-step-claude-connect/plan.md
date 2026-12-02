# Implementation Plan: MG-587 One-step Claude connect

**Branch**: `587-mg-587-one-step-claude-connect` | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/587-mg-587-one-step-claude-connect/spec.md`

## Summary

Paste a Claude API key, press Connect, and the studio is connected to the newest Opus the key can use. A Qt-free core
`mg::ai::ClaudeConnector` owns the decision logic (key shape, model-list parsing and pagination, newest-Opus selection,
typed errors, commit order with rollback, key redaction) behind two ports: a models port (one page per call) and a
commit port (store key, record consent, apply profile, rollback). The service layer supplies
`mg::qt::HttpClaudeModelsPort` (GET `/v1/models?limit=1000[&after_id=...]` through the single guarded transport, with an
injectable transport function used by the scripted mock) and `mg::qt::StudioConnectCommitPort` (Windows Credential
Manager via `CredentialStore`, persistent `ConsentStore` grant, `ProviderSettings` + network allowlist + provider profile
registry in `QSettings`, snapshot/rollback). The studio gets `mg::gui::ConnectClaudeDialog`: one masked key field, the
consent statement, one Connect button, a status line and, when no Opus exists, a "Use <model>" offer.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX
**Primary Dependencies**: mg_core (`mg::Json`, `mg::ai::ProviderFailure`), mg_qtsupport (guarded transport, credential
store, consent store, provider settings/profiles), mg_gui (Qt Widgets, QtConcurrent already linked)
**Storage**: Windows Credential Manager (key only); per-user QSettings (provider settings, network allowlist, provider
profiles, consent) - no secret ever written there; the workspace is not written
**Testing**: Qt-free `core.claude_connect` (core_standalone, every preset incl. core-only), QtTest
`test_claude_connect` (scripted mock transport, labelled mock, plus one loopback mock server through the real
guarded transport), QtTest `test_connect_claude_dialog` (offscreen GUI)
**Target Platform**: Windows x64
**Project Type**: desktop application (core library + service layer + Qt Widgets)
**Performance Goals**: not timed (no benchmarks); bounded by the 30 s model-list timeout per page, 10 pages
**Constraints**: core Qt/network-free; no real provider call in any test; key never in text outside the credential store
**Scale/Scope**: up to 10 000 listed models (10 pages x 1000)

## Constitution Check

| Principle | Status |
|---|---|
| I Native Windows toolchain | Pass: MSVC/CMake presets only |
| II Offline deterministic core | Pass: connector logic is pure; network only in mg_qtsupport through the guarded transport after the person presses Connect |
| III Safe optional integrations | Pass: Claude stays opt-in; consent statement shown and recorded; official origin only; no automatic retry, no silent fallback (no-Opus offer requires a second confirm) |
| IV MIDI correctness | Not affected |
| V Test-first | Pass: red-phase logs before implementation; mock transport labelled mock, never a real-model claim |
| VI Honest claims | Pass: no real connect claimed (MG-606 is the owner-capped real check) |
| VII Privacy | Pass: key only in Windows Credential Manager; redaction of every message; security scan test |
| Studio 2.0 | Pass: provider profile reference only (no secret); the durable workspace is not mutated by connect; settings changes atomic with rollback |

Post-design re-check: unchanged (pass).

## Project Structure

### Documentation (this feature)

```text
specs/587-mg-587-one-step-claude-connect/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/claude-connect.md
├── checklists/requirements.md, checklists/review.md
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/ai/claude_connect.h        # core: model list parsing, selection, ports, ClaudeConnector
src/ai/claude_connect.cpp
include/midigenesis/qt/claude_connect_service.h # service: HTTP models port, studio commit port
src/qt/claude_connect_service.cpp
src/gui/connect_claude_dialog.h/.cpp           # ConnectClaudeDialog
tests/core_standalone/claude_connect_check.cpp  # core.claude_connect (registered in tests/CMakeLists.txt)
tests/qt/test_claude_connect.cpp                # every path with the scripted mock transport + security scan
tests/gui/test_connect_claude_dialog.cpp        # dialog, keyboard, accessibility, no echo
docs/round4/research/mg-587-one-step-claude-connect.md
docs/guides/provider-operations.md              # "Connect Claude" section
```

**Structure Decision**: three layers following ADR 0001/0004/0007: decisions in core, I/O in the service layer, widgets
in mg_gui. The connector does not construct a Messages adapter (the factory-only rule stays intact); it performs one
GET per page with the same transport and the same headers as the adapter.

## Design

### Thread and transaction boundaries

1. Window thread: `ConnectClaudeDialog` trims the key, checks consent acceptance and shape (`validateKeyShape`), then
   runs `ClaudeConnector::validate` on a worker (QtConcurrent) with a cancel flag.
2. Worker: pages are fetched sequentially (`ClaudeModelsPort::fetchPage`), parsed and merged; failures are classified
   to `ConnectErrorKind`; every message passes `redactKey`.
3. Window thread: `ClaudeConnector::commit(key, outcome, acceptAlternative)` calls `storeKey`, `recordConsent`,
   `applyProfile` in that order; the first failure calls `rollback()` (restores the previous key or removes the new one,
   revokes a grant that did not exist before, restores the previous provider/network/profile settings) and returns
   `StoreFailed`.

### Network

Request-scoped `NetworkSettings` for the check: `ApprovedRemote` with exactly the official `api.anthropic.com:443`
entry (for a loopback test base URL: `LocalOnly`). Headers: `anthropic-version` (pinned `kAnthropicApiVersion`),
`authorization: Bearer <key>`; header list cleared after the call. 1 MiB response bound per page, 30 s timeout.

### Selection

Opus = `line == "opus"` when the `line` key is present (null = no line); otherwise display name containing "Opus".
Order: active before deprecated, retired excluded, then `created_at` descending (RFC 3339 compared after normalising to
UTC seconds; unparsable or epoch = oldest), then the API's list index ascending. Best available when no Opus: line rank
Opus > Sonnet > Haiku > other/none, then the same order.

### Error mapping

| Source | Kind |
|---|---|
| shape check fails | `key_format` (nothing sent) |
| consent not accepted | `consent_missing` (nothing sent) |
| 401 / `authentication_error` | `invalid_key` |
| 403 / `permission_error` | `no_access` |
| 429 / `rate_limit_error`, 529 / `overloaded_error` | `rate_limited` |
| transport network error, timeout, TLS, policy refusal | `network` |
| other 4xx/5xx, billing | `provider_error` |
| unparsable page, more than 10 pages, missing `last_id` with `has_more` | `malformed` |
| empty list | `no_models` |
| no Opus | `no_opus` (offered model attached) |
| commit step fails | `store_failed` |
| cancel | `cancelled` |

## Complexity Tracking

None.
