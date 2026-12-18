# Implementation Plan: real_validation connect uses the key ring (MG-3452)

**Branch**: `feat/mg-3437-3462-cli-messages` | **Date**: 2026-12-18 | **Spec**: [spec.md](spec.md)

## Summary

In `cmdConnect` (tests/tools/real_validation.cpp, the mg_real_run client) take the Claude key from the key ring when
`resolveShare` selected the ring route (`g_share.ring`): open it with `ensureRing`, then use the same credential source
as bench and aisong (mock: the mock ring key; real: `qt::makeKeyRingCredentialSource` over the Credential Manager vault).
Record source, label, length and masked tail only; refuse `--key-file` beside `--share`. One new test slot in
tests/qt/test_real_validation_connect.cpp (mock ring, no key file, no network).

## Technical Context

**Language/Version**: C++20, Qt 6 Core/Network (paid-run client, never mg_core)
**Primary Dependencies**: ai::KeyRingSession, qt::CredentialKeyVault, qt::makeKeyRingCredentialSource (existing)
**Testing**: `test_real_validation_connect connectUsesKeyRing` (new slot, registered as its own CTest); existing slots
unchanged
**Constraints**: no key text printed, logged or written; no network in tests; nothing reserved or charged
**Scale/Scope**: ~40 lines in cmdConnect; one test slot

## Constitution Check

- III Safe integrations / VII privacy: key text never leaves memory except to the connector; masked tail only. PASS
- V Verification: mock ring test greps the whole output folder and stdout for the key text. PASS
- Offline default: test uses the mock model-listing transport. PASS

## Project Structure

```text
tests/tools/real_validation.cpp                  # cmdConnect key source
tests/qt/test_real_validation_connect.cpp        # connectUsesKeyRing
tests/qt/CMakeLists.txt                          # registration of the slot test
```

## Complexity Tracking

None.
