# Implementation Plan: A local server token can be stored

**Branch**: `spec/t1-c` | **Date**: 2026-12-24 | **Spec**: [spec.md](spec.md) | **Depends on**: MG-178 (local compatible server), MG-4824 (what a failed removal answers)

## Summary

One validated write puts a local server's token in the credential store under the existing target for its host and
port; the account service stores it with Save local connection and removes the old target when the host or port changes.
The existing reader sends it only to that server. The page gets a hidden field and a stored/not stored line; those and
every new text wait for the owner's yes, so they are built last, after the yes (two steps, one part each).

## Technical Context

**Language/Version**: C++20, Qt 6 (support library src/qt, Widgets src/gui).
**Primary Dependencies**: `CredentialStore` (Windows Credential Manager, Secret Service, Keychain; tests: in-memory),
`compatibleTokenTarget`, `makeCompatibleTokenSource`, `AiAccountService`, `AiSettingsPage`.
**Storage**: the platform credential store only; never the settings file.
**Testing**: CTest `test_local_compatible`, `test_ai_account`, `test_ai_settings_page` (offscreen); in-memory store,
stand-in loopback server (QTcpServer, as test_local_compatible does); `MG_NO_LIVE_CALLS=1`.
**Target Platform**: Windows x64 of record; Linux, macOS development (their stores exist).
**Constraints**: TLS for non-loopback; no key in settings, logs, records or projects; no new text before the owner's yes.
**Scale/Scope**: about 5 source files and 3 tests; step A (no text) and step B (texts, after the yes).

## Constitution Check

- I Native toolchains: C++/Qt only. Pass.
- II Offline default: saving contacts nobody; the token goes only to the configured server. Pass.
- III Safe integrations: TLS rule, host-and-port binding, secure credential storage, masked logs. Pass.
- VI Honest claims: the guide says what the page does; the Models text stays true. Pass.
- VII Privacy: secret in the credential store only, masked everywhere. Pass.
- Core stays Qt-free: nothing in mg_core changes. Pass.

Re-check after design: unchanged, Pass.

## Design

| Piece | File | Step | What changes |
|---|---|---|---|
| Validated write | include/midigenesis/qt/localserver.h, src/qt/localserver.cpp | A | `Result<bool> writeCompatibleToken(CredentialStore&, const QString& baseUrl, const QString& token)`: `cred.token_invalid` by `validateCompatibleToken` (1..512 characters from `!` to `~`); `cred.token_needs_tls` for `http` and `!endpointIsLoopback(baseUrl)`; `mg::ai::registerSessionSecret`; `store.write(compatibleTokenTarget(baseUrl), t)`; read back; a store error keeps its code and its text is masked |
| One check in every store | include/midigenesis/qt/credentials.h, src/qt/credentials.cpp, credentials_keychain.cpp, credentials_secret_service.cpp | A | `validateStoredSecret(target, secret)`: the token check for a token's target, the key check for every other |
| Names of one server | src/qt/localserver.cpp `compatibleTokenTargets` | A | the three names of this computer on one port; used by Remove local connection and the save |
| Read masks | src/qt/localserver.cpp `makeCompatibleTokenSource` | A | a read token is registered for masking too (as `readClaudeKey`) |
| Account | include/midigenesis/qt/ai_account.h, src/qt/ai_account.cpp | A | `updateLocalConnection(..., std::optional<QString> token)`: a non-empty token goes through `writeCompatibleToken` first; then the old targets are removed; a failed write at another address keeps the old connection; result says stored / removed / left / refused code / old connection kept; `hasLocalToken(settings)` |
| Page | src/gui/ai_settings_page.cpp/.h | B (after the yes) | the hidden field `aiLocalToken` (echo mode Password, cleared after Save, disabled without a saved address), the stored line, the status texts of the contract |
| Guide | docs/guides/ai-composer.md:1097-1100 | B (or the fallback) | where the field is and the https rule; fallback text if the owner declines |

## Overlap

MG-4611 (row 30) edits connect_claude_dialog.cpp and settings_window.cpp, not these files. MG-4614 touches no credential
code. Disjoint.

## Project Structure

```text
specs/4613-mg-4613-local-server-token-can-be-stored/{spec,plan,research,data-model,quickstart,tasks}.md
specs/4613-mg-4613-local-server-token-can-be-stored/contracts/local-token.md
src/qt/localserver.cpp, include/midigenesis/qt/localserver.h
src/qt/ai_account.cpp, include/midigenesis/qt/ai_account.h
src/gui/ai_settings_page.cpp, src/gui/ai_settings_page.h
tests/qt/test_local_compatible.cpp, tests/qt/test_ai_account.cpp, tests/gui/test_ai_settings_page.cpp
docs/guides/ai-composer.md
```
