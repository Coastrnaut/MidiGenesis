# Implementation Plan: Credential store and transcript cipher on Linux (MG-989)

**Branch**: `feat/mg-989-991-linux-qt-hosts` (group L3) | **Date**: 2026-12-07 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/989-mg-989-linux-credential-store/spec.md`

## Summary

Add a credential-store seam to the Qt service layer (mg_qtsupport): one factory `makePlatformCredentialStore()` that
returns the unchanged Windows Credential Manager store on Windows and a Secret Service store on Linux. The Secret
Service store holds the portable policy (key validation, refusal codes, redaction) and talks to the keyring through a
small backend interface; the production backend is a QtDBus transport compiled only on Linux when Qt6::DBus is found,
otherwise a backend that always answers "unavailable". Every direct `make_shared<WindowsCredentialStore>()` in src/gui
and src/qt goes through the factory. A transcript-cipher seam `makePlatformTranscriptCipher()` returns the DPAPI cipher
on Windows and a refusing cipher elsewhere; the audit store keeps its Windows bytes and message and gets a
Linux-specific refusal message. Tests: `qt.r7_credential_store`, `qt.r7_transcript_cipher_linux`.

## Technical Context

**Language/Version**: C++20 (MSVC on Windows; GCC/Clang on Linux through the L1 presets)
**Primary Dependencies**: Qt 6 Core (existing); Qt 6 DBus on Linux only (optional; absent means "unavailable")
**Storage**: none new; credentials only in the OS keyring
**Testing**: Qt Test program in the mg_qt_tests runner, registered as `qt.r7_credential_store` and
`qt.r7_transcript_cipher_linux` from tests/r7/linux_qt/linux_qt.cmake
**Target Platform**: Windows x64 (primary, byte-identical), Linux x64 (second platform)
**Project Type**: desktop application, Qt service layer
**Performance Goals**: every keyring call bounded by a 5 s D-Bus timeout
**Constraints**: mg_core Qt-free; no network; no credential in any file; no prompt; Windows behaviour unchanged
**Scale/Scope**: about 6 call sites, 3 new source files, 2 tests

## Constitution Check

- I Native Windows toolchain: Windows path untouched; Linux additions follow the 2026-12-06 platform amendment. PASS
- II Local-first, offline: the session bus is a local socket; no network, no fallback. PASS
- III Safe optional integrations: Qt DBus optional and Linux-only; missing means a clear refusal. PASS
- IV MIDI correctness: not affected. PASS
- V Test-first: the two named tests are written with the mock backend before the D-Bus transport. PASS
- VI Honest quality: the Linux real-keyring case is skipped with a named reason when no keyring is reachable; no claim
  of a Linux run is made from the Windows agent machine. PASS
- VII Privacy: no credential in files, logs or fixtures; mock keys only; detail text redacted. PASS

## Project Structure

```text
include/midigenesis/qt/credentials.h          # + SecretStatus, SecretReply, SecretServiceBackend,
                                              #   SecretServiceCredentialStore, makeSecretServiceBackend,
                                              #   makePlatformCredentialStore
include/midigenesis/qt/transcript_cipher.h    # + UnavailableTranscriptCipher, makePlatformTranscriptCipher
src/qt/credentials.cpp                        # + makePlatformCredentialStore
src/qt/credentials_secret_service.cpp         # new: portable Secret Service store policy
src/qt/secret_service_dbus.cpp                # new: QtDBus transport (Linux + Qt6::DBus), else unavailable backend
src/qt/transcript_cipher.cpp                  # + UnavailableTranscriptCipher, factory
src/qt/auditstore.cpp                         # Linux-specific refusal message (Windows text unchanged)
src/qt/CMakeLists.txt                         # Linux: optional Qt6::DBus, MG_HAVE_QTDBUS
src/qt/ai_account.cpp, src/gui/{ai_connection,ai_connection_wiring,ai_settings_page,connect_claude_dialog,panels,
  provider_studio}.cpp                        # factory instead of the Windows store
tests/r7/linux_qt/test_r7_credential_store.cpp, test_r7_transcript_cipher_linux.cpp, linux_qt.cmake
tests/CMakeLists.txt                          # one include line
```

**Structure Decision**: the seam lives in the Qt service layer (the store needs QString and Qt DBus), not in
core/platform.h (Qt-free, owned by L2). The `_WIN32` tests stay only in the files that include OS headers and in the
two factories.

## Out of scope (follow-ups reported to the lead)

- Linux transcript and audit encryption (needs a workspace scheme value and schema migration).
- `midigenesis_ws studio keys` on Linux (midigenesis_ws may not link mg_qtsupport, MG-332); it keeps refusing with
  `studio.host.no_key_store`.
- Studio UI strings that name "Windows Credential Manager" (text-only; they stay byte-identical on Windows).

## Complexity Tracking

None.
