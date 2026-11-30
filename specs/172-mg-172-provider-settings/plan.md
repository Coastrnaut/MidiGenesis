# Implementation Plan: MG-172 Provider settings

**Branch**: `main` (spec dir `172-mg-172-provider-settings`) | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/172-mg-172-provider-settings/spec.md`

## Summary

Service layer (`include/midigenesis/qt/providersettings.h`, `src/qt/providersettings.cpp`, Qt Core only):
`ProviderChoice {Offline, LocalCompatible, Claude}`, `ProviderLimits`, `ProviderSettings` (versioned,
per-user QSettings group `providers/`), validators (`validateModelId`, `validateLimits`), the secure
`migrateProviderSettings()` (legacy keys -> v1, key-like values moved to the MG-169 credential store
when valid and none stored, always erased; future versions untouched), `capabilitiesFor()`, and
converters to the existing adapter configurations (`claudeConfigFrom`, `localConfigFrom`,
`consentRequestFor`). The Claude adapter gains an optional `workspaceId` (validated by
`validateWorkspaceId` in `claude.h`; header `anthropic-workspace-id` only when non-empty; an invalid
value refuses before any connection). GUI: the Models panel gains a provider section (provider combo,
model id, endpoint, limits, capability summary, workspace id, masked API key field with save/remove
through an injectable `CredentialStore`, MG-170 local-profile add/remove list). The studio gains
`composeWithProvider()` and a replaceable consent prompter: Claude-backed planning asks the MG-171
dialog first and never starts a job without Allow.

## Technical Context

**Language/Version**: C++20, MSVC 2022 (/W4 /WX) | **Primary Dependencies**: Qt 6 Core (QSettings), Widgets (panel), existing mg_qtsupport (claude, credentials, consent, netpolicy)
**Storage**: per-user QSettings group `providers/` (no secrets); keys only in Windows Credential Manager (MG-169)
**Testing**: `tests/qt/test_provider_settings.cpp` (settings, migration, validators, workspace header vs 127.0.0.1 mock, source scan); `tests/gui/test_provider_panel.cpp` (offscreen panel, key field with in-memory store, local profiles, studio consent with scripted prompter and mock server)
**Target Platform**: Windows x64 | **Constraints**: no real network, no real key, core untouched, single transport (`guardedPostJson`)
**Scale/Scope**: 2 new source files, panel/main-window extensions, 2 new test suites, docs, threat register

## Constitution Check

| Principle | Check | Status |
|---|---|---|
| I Native toolchain | MSVC/CMake presets, Qt 6 | PASS |
| II Offline core | all new code in mg_qtsupport / mg_gui; core untouched; Offline default | PASS |
| III Safe integrations | explicit provider choice, consent before contact, single guarded transport, no hidden fallback | PASS |
| V Test-first | red-phase log before implementation | PASS |
| VII Privacy | keys only in Credential Manager; migration erases secrets from settings; workspace id never logged with keys | PASS |

Post-design re-check: PASS.

## Project Structure

```text
include/midigenesis/qt/providersettings.h   # NEW
src/qt/providersettings.cpp                 # NEW
include/midigenesis/qt/claude.h, src/qt/claude.cpp   # workspaceId + validateWorkspaceId
src/gui/panels.h/.cpp                       # provider section in ModelManager
src/gui/mainwindow.h/.cpp                   # composeWithProvider, consent prompter, wizard gating
tests/qt/test_provider_settings.cpp         # NEW
tests/gui/test_provider_panel.cpp           # NEW
docs/security/threat-register.json, docs/security/threat-model.md, docs/security.md
```

## Migration

Settings group `providers/` with `providers/version = 1`. Legacy (unversioned) keys: `llm/endpoint`,
`llm/model` -> local-compatible endpoint/model; `claude/model` -> Claude model. Secrets: any key in
`llm/*`, `claude/*`, `providers/*` whose name contains key/token/secret/password, or whose value
`redactSecrets()` changes, is removed; when it passes `validateApiKey` and the store has no key, it is
written to the store first. A version > 1 is reported `unsupported` and nothing is written. Migration
runs at panel construction and is idempotent.

## Fixtures and oracles

Hand-written legacy INI files (temporary directories) with the fake key `test-key-not-real-0000-migr`;
oracle: raw file bytes must not contain the key after migration. In-memory `CredentialStore` fake for the
key field; one unique Windows Credential Manager target (`MidiGenesis/test-mg172-<pid>`) for a round trip,
deleted afterwards. `MockHttpServer` for the workspace header and the studio consent path. Source-scan
oracle over `src/` and `include/` for Claude model id patterns.

## Negative tests

invalid model ids (empty, spaces, URL, 129 chars); limits out of range; malformed workspace ids;
malformed key not stored; local profile with public IP / name / loopback / port 0; future-version file
untouched; consent denied -> no job, 0 connections; Offline/no key/no model -> gate reason, 0 connections.

## Research citations

Official API overview (workspace header, `wrkspc_` id example) re-fetched 2026-11-30 (research.md);
S066 (destination host), S072 (data handling disclosure in consent text).

## Gate

`test_provider_settings`, `test_provider_panel`, historical suites (`test_studio` incl. accessibility,
`test_claude_messages`, `test_credentials`, `test_consent`, `test_consent_dialog`, `test_endpoint_policy`),
native Debug/Release and core gates; `governance.threat_model` clean.

## Complexity Tracking

None.

## Amendment: key file and accounts (owner decision 2026-11-30)

`ProviderSettings` gains `keyFilePath` and `selectedAccount` (sanitised: no key-like text, e-mail or `credential-manager`). `ModelManager` owns a shared `mg::ai::AccountPool`, loads the configured file at startup (`reloadKeyFile`), applies `resolveKeySelection`, and exposes `loadKeyFile`, `stopUsingKeyFile`, `switchAccount`, `saveAccountToKeyFile`, `saveAccountToCredentialManager`, `showAccountNotice`. `claudeConfig` uses `makeAccountCredentialSource`; `MainWindow::composeWithProvider` wraps the adapter in `AccountFailoverProvider` and posts notices to the GUI thread. The gate reason reports an exhausted key file. Details and the failover policy: MG-169 plan amendment.
