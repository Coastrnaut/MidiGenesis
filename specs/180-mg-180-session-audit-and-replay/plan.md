# Implementation Plan: MG-180 Session audit and replay

**Branch**: `main` (spec dir `180-mg-180-session-audit-and-replay`) | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/180-mg-180-session-audit-and-replay/spec.md`

## Summary

Core (`include/midigenesis/ai/audit.h`, `src/ai/audit.cpp`, Qt-free):
- Canonical hashing (`sha256Hex` from `core/project.h` over `Json::dump()` of canonical objects):
  `requestSchemaHash`, `requestHash`, `responseHash`.
- `AuditRecord`, `SessionAudit` (version 1, nondeterminism note constant, record cap 1 000 + overflow
  count, accepted score hash), `auditToJson` / `auditFromJson` (newer version refused).
- `RecordingProvider` (outermost decorator): records each exchange; with transcripts on, stores the
  MG-179-redacted request and response (text, tool calls, stop reason, usage) and flags responses whose
  redaction changed them; never stores keys (secret redaction also on request ids).
- `ReplayProvider` (`isMock()==true`, kind offline, name `replay:<provider>`): serves recorded
  responses in order after verifying the request hash; typed failures `replay.diverged`,
  `replay.exhausted`, `replay.no_transcript`, `replay.truncated_audit`; reports
  `redactionAltered()`.
- `kNondeterminismNote`.

Qt (`include/midigenesis/qt/auditstore.h`, `src/qt/auditstore.cpp`):
- `encodeAuditFile(audit, encrypt)` / `decodeAuditFile(bytes)`: header `MGAUDIT1 plain <sha256>\n` +
  JSON, or `MGAUDIT1 dpapi\n` + base64 of `CryptProtectData` (current user, UI forbidden) output;
  integrity checked on load (`audit.integrity`, `audit.decrypt_failed`, `audit.format`).
- `AuditStore` (dir, retention 0..365 days, policy): `save`, `load`, `purgeExpired(now)` (file
  modification time), `deleteSession`, `deleteAll`, `sessions`; `defaultAuditDirectory()`.
- `src/qt/CMakeLists.txt` links `Crypt32` (DPAPI).

Docs: audit/replay and nondeterminism section in the guide; threat T11 implemented.

## Technical Context

**Language/Version**: C++20, MSVC 2022 (/W4 /WX) | **Primary Dependencies**: Windows Crypt32 (DPAPI, system library), Qt Core
**Storage**: per-user app data `audits/<id>.mgaudit` (only when retention > 0) | **Testing**: `tests/unit/test_audit.cpp`, `tests/qt/test_audit_replay.cpp`, `core.provider_ops` step
**Target Platform**: Windows x64 | **Constraints**: core Qt-free; replay offline; no secrets stored; deterministic hashes
**Scale/Scope**: 4 new source files, CMake link, 2 test suites, threat register, guide

## Constitution Check

| Principle | Check | Status |
|---|---|---|
| II Offline deterministic core | audit/replay in core; replay needs no network; deterministic pipeline reproduces bytes; provider output labeled nondeterministic | PASS |
| III Safe integrations | replay is never a real model (`isMock`); no hidden fallback | PASS |
| IV Atomic saves | `QSaveFile` for audit files | PASS |
| V Test-first | red log before `audit.h` | PASS |
| VII Secrets/privacy | redacted transcripts, optional per-user encryption, retention + deletion | PASS |

Post-design re-check: PASS.

## Project Structure

```text
include/midigenesis/ai/audit.h, src/ai/audit.cpp             # NEW core
include/midigenesis/qt/auditstore.h, src/qt/auditstore.cpp   # NEW Qt (DPAPI)
src/qt/CMakeLists.txt                                        # + Crypt32
tests/unit/test_audit.cpp, tests/qt/test_audit_replay.cpp    # NEW
tests/core_standalone/provider_ops_check.cpp                 # + audit step
docs/security/threat-register.json, threat-model.md, docs/guides/provider-operations.md
```

## Migration

None (new format, version 1).

## Fixtures and oracles

End-to-end: plan JSON answer from a 127.0.0.1 mock (synthetic plan), `planWithModelFallback` ->
`requestFromPlan` -> `gen::composeSong` -> `midi::writeSmf(compositionToSmf)` -> SHA-256; oracle is
the hash recorded at acceptance. Hash oracle: SHA-256 recomputed in the test over the documented
canonical JSON.

## Negative tests

divergent request; exhausted; no transcript; truncated audit (cap); newer version; tampered plain file;
tampered encrypted blob; wrong header; key/path/personal terms absent; encrypted file has no readable
plan text; retention 0 saves nothing; purge by age.

## Research citations

Microsoft Learn "CryptProtectData function" (verified 2026-11-30) for DPAPI semantics; S066 for the
request id header; constitution II for nondeterminism labeling. See research.md.

## Gate

`test_audit`, `test_audit_replay`, `core.provider_ops`, provider suites, `governance.threat_model`,
`governance.architecture`; Debug/Release; core-only build.

## Complexity Tracking

None.
