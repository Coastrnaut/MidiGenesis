# Implementation Plan: MG-139 Provider networking policy

**Branch**: `main` (spec dir `139-mg-139-provider-networking-policy`) | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Add `include/midigenesis/qt/netpolicy.h` + `src/qt/netpolicy.cpp` (mg_qtsupport, never mg_core):
`NetworkMode {Offline, LocalOnly, ApprovedRemote}` (default Offline), `AllowlistEntry {host, port=443,
label, known}`, `NetworkSettings {mode, allowlist}`, `knownProviderEntries()` (Anthropic API host,
inactive until added), `evaluateEndpoint(url, settings) -> PolicyDecision {allowed, code, reason, url}`
with no DNS, and QSettings load/save under `network/*`. `LlmEndpointConfig` gains `NetworkSettings
network` (default Offline); `OpenAiCompatibleProvider::complete` evaluates the policy before creating
any socket and keeps `ManualRedirectPolicy`. `validateLoopbackUrl` becomes the LocalOnly evaluation.
The Models panel gets a mode selector (persisted) and shows the active allowlist; the local-LLM gate
also requires mode ≠ Offline. Docs updated (security, engines guide, README line).

## Technical Context

**Language/Version**: C++20 / MSVC 19.51

**Primary Dependencies**: Qt 6.11.1 Core/Network (QUrl, QHostAddress, QSettings) in mg_qtsupport only

**Storage**: per-user QSettings (`network/mode`, `network/allowlist`)

**Testing**: QtTest `test_netpolicy` (endpoint table ≥ 12 cases, settings round trip, offline zero-connection with QTcpServer on 127.0.0.1), updated `test_llm_client`, `test_studio`

**Target Platform**: Windows 11 x64

**Project Type**: library + desktop app

**Performance Goals**: policy evaluation is pure and sub-millisecond

**Constraints**: no DNS lookups in policy; mg_core untouched; existing local LLM behaviour preserved under LocalOnly

**Scale/Scope**: 1 new module, 3 touched files, 3 test files, 4 docs

## Constitution Check

| Principle | Gate | Status |
|---|---|---|
| II Offline core | policy in mg_qtsupport; default Offline; core has no network | PASS |
| III Safe optional integrations | explicit opt-in mode + explicit allowlist | PASS |
| V Test-first | test_netpolicy fails to build before the module exists | PASS (planned) |
| VI Honest results | no real provider contacted in tests; local fake server only | PASS |
| VII Privacy | settings never written to projects/exports/logs | PASS |

Post-design re-check: PASS.

## Project Structure

```text
include/midigenesis/qt/netpolicy.h, src/qt/netpolicy.cpp
include/midigenesis/qt/llm.h, src/qt/llm.cpp          # network settings in config; policy before request
src/gui/panels.{h,cpp}                                 # mode selector, allowlist display, gate
tests/qt/test_netpolicy.cpp, tests/qt/test_llm_client.cpp, tests/gui/test_studio.cpp
docs/security.md, docs/guides/engines.md, README.md
```

**Structure Decision**: new module inside the existing Qt service library.

## Complexity Tracking

No violations.
