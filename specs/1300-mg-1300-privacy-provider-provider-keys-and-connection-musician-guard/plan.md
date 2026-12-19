# Implementation Plan: Provider key and connection guards

**Branch**: `feat/g002-privacy` | **Date**: 2026-12-19 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1300-mg-1300-privacy-provider-provider-keys-and-connection-musician-guard/spec.md`

## Summary

Three guards on the MG-587 connect, all decided in the Qt-free core (mg::ai):
1. `connectRecoveryOffers(ConnectError)` returns exactly {work_offline, local_model} for a store failure (keyring
   unavailable or locked); the existing commit order (store first, rollback) already writes nothing else. A Qt test
   drives StudioConnectCommitPort with the MG-989 SecretServiceCredentialStore over an "unavailable" mock backend,
   then searches every file of the run folder for the canary; a planted fallback store that writes the key into the
   settings file is found.
2. `keyShapeIssue(value)` adds two refusals to `validateKeyShape` (wrong_provider prefixes, url), surfaced as
   `ConnectError::reason`; `ClaudeConnector::validate` already refuses on the shape before the first request.
3. `ProviderReadiness` (new provider_readiness.h): the listing outcome (selected model, ambiguity), the plan check
   (not_checked / valid / invalid + first reason code) and the generation consent as separate values with separate
   status lines; `mayStartTestGeneration` refuses without its own consent, without a listing, or with an invalid plan.

## Technical Context

**Language/Version**: C++20; Qt 6 only in the AC-1 test (mg_qtsupport)

**Primary Dependencies**: mg::ai claude_connect; mg::orch checkLlmPlanReply (test only); mg::qt StudioConnectCommitPort,
SecretServiceCredentialStore, ConsentStore (AC-1 test)

**Storage**: settings and consent INI files in a QTemporaryDir (AC-1 test)

**Testing**: CTest: `mg_core_tests` check (AC-2, AC-3), `mg_qt_tests` QtTest (AC-1, offscreen)

**Target Platform**: Windows x64 of record; Linux, macOS development

**Project Type**: desktop application (core + Qt service layer)

**Performance Goals**: N/A

**Constraints**: mg::ai stays Qt-free and may not depend on orchestration; no network; mocks only, never counted as
real models; messages never repeat the pasted value

**Scale/Scope**: 3 small core additions, 2 checks

## Constitution Check

- II Offline core / no silent fallback: refusals happen before any request; no automatic provider switch. PASS
- VII Privacy: key never written to a file (checked by canary search); messages redacted. PASS
- III Modular: new header in ai (Qt-free); orchestration used only by the test. PASS
- V Verification: three ACs, each with its plant. PASS

Post-design re-check: PASS.

## Project Structure

```text
include/midigenesis/ai/claude_connect.h        # KeyShapeIssue, keyShapeIssue, ConnectError::reason, RecoveryOffer
src/ai/provider/claude_connect.cpp             # implementation
include/midigenesis/ai/provider_readiness.h    # ProviderReadiness, status lines, mayStartTestGeneration
src/ai/provider/provider_readiness.cpp
tests/core_standalone/provider_key_guard_check.cpp   # AC-2, AC-3
tests/core/CMakeLists.txt                            # backlog.cap_0014.ac02_wrong_value_zero_calls, ac03_statuses_apart
tests/qt/key_custody_recovery_check.cpp               # AC-1, backlog.cap_0014.ac01_keyring_unavailable_no_canary (tests/qt/CMakeLists.txt)
```

**Structure Decision**: extend MG-587's connect module; one new small header for readiness.

## Complexity Tracking

None.
