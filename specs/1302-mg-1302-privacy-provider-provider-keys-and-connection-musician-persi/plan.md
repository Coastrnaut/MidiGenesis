# Implementation Plan: Keep the Claude key for this session only when no keyring is available (MG-1302)

**Branch**: `feat/spec-ahead-1` (spec ahead; a build agent implements later) | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

MG-1300 made a connect whose key cannot be stored fail with `ConnectErrorKind::StoreFailed` and offer
`connectRecoveryOffers` = {WorkOffline, LocalModel} (src/ai/provider/claude_connect.cpp:139). The commit order is
`storeKey` → `recordConsent` → `applyProfile` with rollback (`StudioConnectCommitPort`, src/qt/claude_connect_service.cpp:111),
and `storeKey` writes to whatever `CredentialStore` the port was given. So a session-only connect needs no new commit
logic, only a store that never persists:

1. Qt-free (claude_connect.h): `enum class KeyCustodyChoice { SessionOnly, WorkOffline, LocalModel }`,
   `keyCustodyChoiceName` (`session_only | work_offline | local_model`) and `keyCustodyChoices(const ConnectError&)`:
   the three choices in that order for `StoreFailed`, empty otherwise. `connectRecoveryOffers` is unchanged, so
   MG-1300's contract and test stay as they are.
2. mg_qtsupport (credentials.h): `class SessionCredentialStore : public CredentialStore` holding secrets in a map in
   memory only (`backendName()` "this session only"), validating with `validateApiKey`, wiping a value (overwrite then
   erase) on `remove`, on replacement and in the destructor; `sessionHolds(target)`. No file, no environment variable,
   no QSettings.
3. mg_qtsupport (claude_connect_service.h): `ConnectResult commitSessionOnly(std::string_view key, const ValidationOutcome& v,
   std::shared_ptr<SessionCredentialStore>, std::shared_ptr<ConsentStore>, QString settingsFile, QString target = kClaudeCredentialTarget)`:
   builds a `StudioConnectCommitPort` over the session store and commits the existing outcome through
   `ClaudeConnector::commit` (no `fetchPage` call; the models port passed is a refusing stub), and appends the notice
   "Claude key kept for this session only" to `ConnectResult::notices`/`statusText`.
The studio window (three buttons in src/gui/connect_claude_dialog.cpp, the session holder owned by the window and read
by the route) is a GUI split.

## Technical Context

**Language/Version**: C++20 (MSVC primary; GCC/Clang dev builds)
**Primary Dependencies**: mg_core ai (`claude_connect.h`); mg_qtsupport (`credentials.h`, `claude_connect_service.h`,
`consent.h`)
**Storage**: none new; the session holder is memory only. Settings and consent are written as for a stored key (no key
text), per FR-008
**Testing**: Qt test `session_key_check` (tests/qt/session_key_check.cpp, `mg_add_backlog_qtest`, offscreen) registered as
`backlog.cap_0016.ac01_keep_key_session_only_without_keyrin` in tests/qt/CMakeLists.txt. It reuses the MG-1300 pattern
(tests/qt/key_custody_recovery_check.cpp: `FixedKeyring` mock Secret Service, scripted MOCK models port, canary key,
QTemporaryDir settings and consent, recursive raw-byte canary search). Regression:
`backlog.cap_0014.ac01_keyring_unavailable_no_canary`, `backlog.cap_0014.ac02_wrong_value_zero_calls`,
`backlog.cap_0014.ac03_statuses_apart` unchanged
**Target Platform**: Windows x64 of record; Linux/macOS dev builds (the mock keyring runs everywhere)
**Project Type**: desktop app with a Qt-free core, CLI and MCP
**Performance Goals**: none
**Constraints**: zero outbound connections (mock models port; the commit makes no request); no key text in any file,
status or log; the choice is the musician's (never automatic)
**Scale/Scope**: about 120 lines, one Qt test

## Constitution Check

- II/III Offline core, safe integrations: nothing is sent while choosing; no second request; no silent choice; the
  offline fallback offer is kept. PASS
- VII Privacy / secure credentials: the key never reaches a file; it is wiped on quit, disconnect, forget and
  replacement; the status says where it is kept. PASS
- V Proportionate verification: one focused Qt test plus MG-1300's tests as regression. PASS
- Qt-free core: the choice rule is in mg_core; the store is in mg_qtsupport. PASS

Post-design re-check: PASS.

## Project Structure

### Documentation (this feature)

```text
specs/1302-mg-1302-privacy-provider-provider-keys-and-connection-musician-persi/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md  tasks.md
├── contracts/session-key.md
└── checklists/requirements.md, checklists/session-key.md
```

### Source Code (repository root)

```text
include/midigenesis/ai/claude_connect.h, src/ai/provider/claude_connect.cpp   # KeyCustodyChoice, keyCustodyChoices
include/midigenesis/qt/credentials.h, src/qt/credentials.cpp                  # SessionCredentialStore
include/midigenesis/qt/claude_connect_service.h, src/qt/claude_connect_service.cpp   # commitSessionOnly
tests/qt/session_key_check.cpp, tests/qt/CMakeLists.txt
tests/governance/gate_core_step/core-step-dropped-tests.tsv                   # row if the core filter drops the test
```

Shared with: MG-1300 (same files; its functions and test unchanged), MG-1301 (`resolveClaudeKeySource` in
key_ring_vault takes a `CredentialStore`; the GUI split passes the window's session holder for the saved-key target
first, so a session-only key counts as the saved key for that session), MG-1303 (connect dialog presentation; its
`connectDialogPresentation` treats `StoreFailed` as a key-custody problem that keeps the dialog open).

**Structure Decision**: a store implementation plus one commit helper; no new connect logic.

## Splits (GUI, studio window slot, new id needed)

- Connect dialog: show the three choices for `StoreFailed`, call `commitSessionOnly` on "this session only", keep the
  holder for the window's life, wipe it on disconnect/forget, and pass it to the Claude route (src/gui/connect_claude_dialog.cpp,
  src/gui/ai_connection.cpp).

## Complexity Tracking

None.
