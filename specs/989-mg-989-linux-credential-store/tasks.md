# Tasks: Credential store and transcript cipher on Linux (MG-989)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/credential-seam.md
**Tests**: requested by the spec (FR-012): `qt.r7_credential_store`, `qt.r7_transcript_cipher_linux`.

## Phase 1: Setup

- [X] T001 Register the new test programs: tests/r7/linux_qt/linux_qt.cmake (mg_test_program in mg_qt_tests, add_test names `qt.r7_credential_store` and `qt.r7_transcript_cipher_linux`) and one include line in tests/CMakeLists.txt before mg_finalize_test_runners()
- [X] T002 Linux-only optional Qt6::DBus in src/qt/CMakeLists.txt (`if(UNIX AND NOT APPLE)` find_package(Qt6 COMPONENTS DBus QUIET); when found link Qt6::DBus and define MG_HAVE_QTDBUS=1); Windows link lines unchanged

## Phase 2: Foundational

- [X] T003 Declare SecretStatus, SecretReply, SecretServiceBackend, SecretServiceCredentialStore, makeSecretServiceBackend() and makePlatformCredentialStore() in include/midigenesis/qt/credentials.h (data-model.md; backend name "Secret Service")
- [X] T004 Declare UnavailableTranscriptCipher (scheme "unavailable") and makePlatformTranscriptCipher() in include/midigenesis/qt/transcript_cipher.h

## Phase 3: User Story 1 - Windows unchanged (P1)

**Independent test**: existing Windows credential/transcript/audit tests unchanged; the platform store on Windows is the Windows Credential Manager.

- [X] T005 [US1] makePlatformCredentialStore() in src/qt/credentials.cpp: Windows returns WindowsCredentialStore, other platforms SecretServiceCredentialStore over makeSecretServiceBackend()
- [X] T006 [US1] Replace every `make_shared<WindowsCredentialStore>()` with the factory in src/qt/ai_account.cpp, src/gui/ai_connection.cpp, src/gui/ai_connection_wiring.cpp, src/gui/ai_settings_page.cpp, src/gui/connect_claude_dialog.cpp, src/gui/panels.cpp, src/gui/provider_studio.cpp
- [X] T007 [US1] Windows-platform case in tests/r7/linux_qt/test_r7_credential_store.cpp (factory backend name `Windows Credential Manager` on Windows, `Secret Service` elsewhere)

## Phase 4: User Story 2 - Linux keyring store (P1)

**Independent test**: mock keyring write/read/remove, validation codes identical to Windows, locked refusal.

- [X] T008 [US2] Portable store policy in src/qt/credentials_secret_service.cpp per contracts/credential-seam.md (validate first with the Windows codes; Ok/NotFound/Unavailable/Locked/Failed mapping; detail through redactSecrets; secret buffers zeroed)
- [X] T009 [US2] QtDBus transport in src/qt/secret_service_dbus.cpp under MG_HAVE_QTDBUS (OpenSession "plain", SearchItems on {application, target}, Unlock without running a prompt, Item.GetSecret, ReadAlias "default", Collection.CreateItem with replace, Item.Delete, Session.Close; every call 5000 ms timeout); else a backend answering Unavailable
- [X] T010 [US2] Mock-backed cases in tests/r7/linux_qt/test_r7_credential_store.cpp: round trip, validation codes, locked refusal (`cred.secret_service_locked`), write failure detail redacted, invalid stored value treated as missing; real keyring round trip with a mock key only on Linux when reachable, else QSKIP "no Secret Service on this machine"

## Phase 5: User Story 3 - refusal without keyring (P1)

**Independent test**: unavailable mock: write refused, read empty, no file under the temp home/settings/data holds the key.

- [X] T011 [US3] Unavailable case in tests/r7/linux_qt/test_r7_credential_store.cpp with HOME, XDG_CONFIG_HOME, XDG_DATA_HOME and QStandardPaths test mode pointed at a QTemporaryDir; scan every file for the mock key bytes (expect none); the backend from makeSecretServiceBackend() on Windows answers Unavailable

## Phase 6: User Story 4 - transcripts and audits refuse on Linux (P2)

**Independent test**: refusing cipher fails protect/unprotect; vault save on a real workspace file fails with no plaintext marker in the files; Linux audit refusal message.

- [X] T012 [US4] UnavailableTranscriptCipher and makePlatformTranscriptCipher() in src/qt/transcript_cipher.cpp (messages per contract)
- [X] T013 [US4] Linux-specific audit refusal message in src/qt/auditstore.cpp (Windows message and `MGAUDIT1 dpapi` bytes unchanged)
- [X] T014 [US4] tests/r7/linux_qt/test_r7_transcript_cipher_linux.cpp: refusing cipher codes and no bytes; TranscriptVault save on a real SQLite workspace fails and the marker is absent from the files; factory scheme `dpapi-user-v1` on Windows, `unavailable` elsewhere; plain audit round trip; encrypted audit on non-Windows refuses with the Linux message

## Phase 7: Polish

- [X] T015 Build (agent-ninja-release through the token) and run the two new tests plus test_credentials, test_credentials_multikey, test_key_file, test_ai_account, test_transcript_dpapi, test_audit_replay, governance.qt_free_core
- [X] T016 Full Release ctest after the final `git merge main` (group step) and governance/docs run

## Dependencies

T001-T004 before the stories; US1 (T005-T007) before US2/US3 tests use the factory; T008 before T010/T011; T012-T013 before T014. T009 is independent of the tests (Linux-only compile).

## Parallel opportunities

T003 and T004 [different headers]; T008 and T012/T013 [different files]; T010 and T014 [different test files].

## Implementation strategy

MVP = US1 + US3 (the seam with Windows unchanged and the safe refusal). Then US2 (keyring store) and US4.
