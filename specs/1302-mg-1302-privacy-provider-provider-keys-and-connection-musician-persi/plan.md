# Implementation Plan: Keep the Claude key for this session only when no keyring is available (MG-1302)

**Branch**: `feat/spec-ahead-1` (spec ahead; a build agent implements later) | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Built 2026-12-31 on top of MG-1300, MG-4855, MG-5303 and MG-4379:

1. `ClaudeConnector::commit` takes the custody. Its result says when only the key store failed (`offersSession`).
2. `CredentialStore` has a place for a `SessionOnlyKey`, set by `MainWindow` for the one store object of the window.
   `readClaudeKey` gives that key first and holds back a stored key that the person has not confirmed.
3. The record is one more name in the record of MG-4379, which already reads as "everything" when it is damaged.
4. The connect window shows the three choices; the AI settings and the Models panel say the state; "Use the stored key"
   confirms. The register of consent windows names the new buttons.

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
include/midigenesis/ai/claude_connect.h, src/ai/provider/claude_connect.cpp   # custody, offersSession
include/midigenesis/qt/credentials.h, src/qt/credentials.cpp                  # SessionOnlyKey, readClaudeKey, enterClaudeKey
include/midigenesis/qt/usersettings.h, src/qt/usersettings.cpp                # the name in the record
src/qt/claude_connect_service.cpp, src/qt/ai_account.cpp                      # commit steps, key states
src/gui/connect_claude_dialog.*, ai_connection.cpp, ai_settings_page.*, panels.*, mainwindow.cpp
tests/qt/session_key_check.cpp, tests/gui/test_connect_claude_dialog.cpp, tests/gui/test_ai_connection_e2e.cpp
tests/resources/privacy/consent-entry-points.json, tests/gui/test_mg1320_consent_windows.cpp
```

Shared with: MG-1300 (same files; its functions and test unchanged), MG-1301 (`resolveClaudeKeySource` in
key_ring_vault takes a `CredentialStore`; the GUI split passes the window's session holder for the saved-key target
first, so a session-only key counts as the saved key for that session), MG-1303 (connect dialog presentation; its
`connectDialogPresentation` treats `StoreFailed` as a key-custody problem that keeps the dialog open).

**Structure Decision**: one place for the key in the existing store object; no new store class (research R5).

## Complexity Tracking

None.
