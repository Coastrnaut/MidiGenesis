# Implementation Plan: Key actions tell the truth when saving or reading fails

**Branch**: `feat/mg-4855-key-actions-truthful` | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4855-mg-4855-key-actions-truthful/spec.md`

## Summary

Connecting asks the key store before it stores anything, checks that the permission was saved, and checks every step of the undoing. The undoing now returns
what it couldn't put back, and the connector builds its message from that. Reading the Claude key separates "nothing is stored" from "can't be read"; the four places
that name the key's state use the difference. Texts and codes: [contracts/key-texts.md](contracts/key-texts.md).

## Technical Context

**Language/Version**: C++20 (MSVC; GCC and Clang on the development platforms)

**Primary Dependencies**: `CredentialStore::holds` (MG-4683), `ai::ClaudeConnector`, `qt::StudioConnectCommitPort`, `qt::readClaudeKey`, `qt::ConsentStore`

**Storage**: none new

**Testing**: CTest with stores in memory, made-up keys, a mock model list, and settings and permission files in a temporary folder

**Target Platform**: Windows x64; Linux and macOS as development platforms

**Project Type**: desktop program and library

**Performance Goals**: at most one more question to the key store per connection, and one per read that finds nothing

**Constraints**: Qt-free core; no key text in a message; nothing is tried again

**Scale/Scope**: 11 product files, 5 test files

## Constitution Check

| Principle | Result |
|---|---|
| I Native toolchains | Pass: the same rule for the Windows, Linux and macOS stores |
| II Local-first, deterministic core | Pass: no new request; a store that can't be read sends nothing |
| III Modular engines | Pass: the core learns the result through the existing port |
| IV Verified MIDI | Not touched |
| V Proportionate, honest verification | Pass: one test per fault, a plant for each |
| VI No unsupported claims | Pass: "may still be stored" where the store can't tell |
| VII Provenance, privacy | Pass: messages pass the existing removal of key text |

Re-checked after the design: no change, no violation to justify.

## Project Structure

```text
include/midigenesis/ai/claude_connect.h, src/ai/provider/claude_connect.cpp                rollback returns a status; the message
include/midigenesis/qt/claude_connect_service.h, src/qt/claude_connect_service.cpp         the question before, the checks after
include/midigenesis/qt/credentials.h, src/qt/credentials.cpp                               readClaudeKey: kKeyStoreUnreadableCode
src/qt/credentials_secret_service.cpp, credentials_keychain.cpp                            the reason: locked, or not there
include/midigenesis/qt/ai_account.h, src/qt/ai_account.cpp                                 KeyState::Unreadable, key test
src/gui/ai_settings_page.cpp, panels.{h,cpp}, ai_connection.cpp                            what the person reads
tests/qt/test_claude_connect.cpp, test_ai_account.cpp, key_custody_recovery_check.cpp
tests/gui/claude_key_routes_check.cpp, test_connect_claude_dialog.cpp
```

**Structure Decision**: every change sits where the fault was; no new file.

## Design

**Before**: `storeKey` reads the earlier key. If it gets nothing, it asks the store whether something is there. "Can't tell" and "there, but not readable" refuse; only
"nothing there" goes on. So the undoing deletes only when the store had said that nothing was there.

**The permission**: `recordConsent` looks at the permission store's last error. A failed save is a failed step. The permission store
remembers which permission it wrote and when. The undoing takes back that one only, looks whether it is gone, and puts back a permission for this session
that it had replaced. After a failed save it first looks whether the permission is there at all; a damaged store gives no permission.
Where a saved permission for the same thing already counts (`savedGrantCounts`), also below one for this session, nothing is written, so nothing saved can be lost.

**The key**: an attempt keeps a check value of its key (`makeKeyMark`, from MG-4683), not the key. `rollback` reads the entry first and changes it only while it has that
check value; it writes the earlier key also when nothing is there after a storing that was reported as failed.

**A removal**: `removeKey` asks the store before the delete and after it, a value that can't be read included.

**After**: `rollback` checks the withdrawal, the settings file and the key. For the key it asks the store when the write or delete reports a failure, because a store can
report a failure and still have done it. The result lists everything that isn't as before.

**Reading**: `readClaudeKey` keeps `cred.none` for "nothing there" and adds `cred.read_failed` for "can't tell". Callers that only ask "is there a usable key?" see no
difference; the texts do.

**Behaviour that changes for Linux and macOS**: a locked or missing keyring is found before the write, not by it. The message still says that the keyring is locked or missing.

## Complexity Tracking

None.
