# Implementation Plan: MG-170 Endpoint policy

**Branch**: `main` (spec dir `170-mg-170-endpoint-policy`) | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/170-mg-170-endpoint-policy/spec.md`

## Summary

Harden the MG-139 policy (`src/qt/netpolicy.cpp`) and the guarded transport (`src/qt/llm.cpp`):
canonical IP literals only (raw host text compared with the normalised host), IPv4-mapped IPv6
refused, IDN compared in ACE form, percent-encoded names refused; `LocalProfile` list in
`NetworkSettings` (persisted as `network/localProfiles`) admitting exact private-LAN literal + port;
`checkResolvedAddresses()` plus an injectable `HostResolver` used by `guardedPostJson` for allowlisted
and loopback host names before any connection; explicit `providerTlsConfiguration()` (VerifyPeer,
TLS 1.2+) applied to HTTPS requests; a test that the source tree has no TLS bypass. Threat T07
mitigation 2 flips to implemented with a residual-risk note.

## Technical Context

**Language/Version**: C++20, MSVC 2022 (/W4 /WX) | **Primary Dependencies**: Qt 6 Core/Network (QHostAddress, QHostInfo, QSslConfiguration)
**Storage**: per-user QSettings (`network/localProfiles`) | **Testing**: `tests/qt/test_endpoint_policy.cpp`; historical `test_netpolicy`, `test_llm_client`, `test_provider_local`, `test_claude_messages`
**Target Platform**: Windows x64 | **Constraints**: no real DNS for remote names in tests, no outbound traffic, core untouched
**Scale/Scope**: netpolicy.{h,cpp}, llm.{h,cpp}, one new test suite, threat register

## Constitution Check

| Principle | Check | Status |
|---|---|---|
| II Offline core | policy stays in service layer; offline refuses before resolution | PASS |
| III Safe integrations | stricter allowlist semantics; resolution only for approved names | PASS |
| V Test-first | red phase first; table-driven oracle | PASS |
| VI Honest claims | positive TLS path not claimed; residual rebinding window recorded | PASS |

Post-design re-check: PASS.

## Project Structure

```text
include/midigenesis/qt/netpolicy.h   # LocalProfile, NetworkSettings::localProfiles, HostResolver, checkResolvedAddresses, systemHostResolver, isNonPublicAddress
src/qt/netpolicy.cpp                 # canonical/mapped/IDN/percent checks, local profiles, persistence, resolution check
include/midigenesis/qt/llm.h         # GuardedHttpRequest::resolver; providerTlsConfiguration()
src/qt/llm.cpp                       # resolution check + TLS configuration in guardedPostJson
tests/qt/test_endpoint_policy.cpp    # NEW
docs/security/threat-register.json, docs/security/threat-model.md, docs/security.md
```

## Migration

Existing settings without `network/localProfiles` load an empty list. All MG-139 table rows keep their
codes (`test_netpolicy` unchanged is the regression oracle).

## Fixtures and oracles

Endpoint table written from OWASP SSRF guidance (S083) categories: integer/hex/octal/short IPv4,
padded IPv6, mapped IPv6, IDN look-alike, percent-encoded host, userinfo, LAN without profile;
injected resolver results for rebinding.

## Negative tests

All rows above; profile on other port/host; profile for metadata/public host ignored; invalid stored
profiles -> offline; rebinding -> zero connections; TLS to plain listener fails; source scan.

## Research citations

S083 (OWASP SSRF prevention: allowlists, no redirects, resolve and validate, mapped addresses), S084
(RFC 9110 redirects), S076 (MCP security SSRF notes), S066 (official endpoint).

## Gate

`test_endpoint_policy` and historical network suites green in Debug/Release; core preset green;
`governance.threat_model` clean.

## Complexity Tracking

None.
