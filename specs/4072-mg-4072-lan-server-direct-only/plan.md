# Implementation Plan: A request to an approved LAN server never goes through a proxy, and every non-public address range is refused

**Branch**: `fix/mg-4072-lan-server-direct-only` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/4072-mg-4072-lan-server-direct-only/spec.md`

## Summary

Three small changes in the Qt network layer and its tests. (1) One named proxy choice, `requestGoesDirect(decision)` in
netpolicy, answers true for `net.ok_loopback` and `net.ok_local_profile`; the one transport line at src/qt/llm.cpp:348
calls it instead of comparing with loopback only. Nothing else in llm.cpp changes (MG-3906's address handling stays).
(2) `isNonPublicLiteral` (src/qt/netpolicy.cpp:45-58) gains 0.0.0.0/8, 192.0.0.0/24, 198.18.0.0/15, 240.0.0.0/4 (with
255.255.255.255) and fec0::/10, and judges 64:ff9b::/96 and 2002::/16 by the IPv4 address they carry. Literals and resolved
addresses share it, so both refuse (`net.private_address`, `net.resolved_private`). (3) Tests: exact codes in every row
of the spelling table, one row per range, the proxy choice with a stand-in proxy, and `net.dns_failed` through the
transport.

## Technical Context

**Language/Version**: C++20, MSVC (Windows of record), Qt 6 network module
**Primary Dependencies**: QtNetwork (QHostAddress, QNetworkProxy, QNetworkAccessManager)
**Storage**: none
**Testing**: QtTest in mg_qt_tests: tests/qt/test_endpoint_policy.cpp, tests/qt/test_local_compatible.cpp
**Target Platform**: Windows x64 primary; Linux and macOS compile the same code (no platform branch)
**Project Type**: desktop application, Qt network layer (src/qt), Qt-free core untouched
**Performance Goals**: none (constant-time address checks)
**Constraints**: zero outbound connections in tests (planted loopback servers, a stand-in loopback proxy, planted
resolvers); the LAN address is never contacted; MG-1365 ruling (default "no proxy", MG-1196) kept; MG-3906 untouched
**Scale/Scope**: about 30 product lines, about 60 test lines

## Constitution Check

- I. Native toolchains: C++ and CMake only; no new tool. Pass.
- II. Offline default: the change narrows where data may go (direct to the approved address; more ranges refused). No new
  connection, no fallback, no resend. Pass.
- III. Modular engines: mg_core does not change and gains no Qt. Pass.
- V. Proportionate verification: each acceptance criterion has a test with a planted fault (three faults). Pass.
- VI. Honest claims: the spec says AC-1 is shown on the transport's proxy choice, not on a real LAN send (Assumptions).
  Pass.
- VII. Privacy: the prompt and token to a LAN server no longer go to a proxy; tests use no key. Pass.

## Project Structure

### Documentation (this feature)

```text
specs/4072-mg-4072-lan-server-direct-only/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/policy.md
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/qt/netpolicy.h   # requestGoesDirect declaration
src/qt/netpolicy.cpp                 # requestGoesDirect; isNonPublicLiteral ranges and embedded IPv4
src/qt/llm.cpp                       # line 348 only: calls requestGoesDirect
tests/qt/test_endpoint_policy.cpp    # exact codes, range rows (literal and resolved), dns_failed through the transport
tests/qt/test_local_compatible.cpp   # the proxy choice with the stand-in proxy, next to MG-1196's loopback case
```

**Structure Decision**: the Qt network layer only; no GUI file (nothing for slot 8), no CMake change (both tests already
exist in mg_qt_tests).

## Planted faults

Applied from a scratchpad patch, rebuilt, run and reverted; never committed:
- `MG_PLANT_4072_LOOPBACK_ONLY`: requestGoesDirect answers true for `net.ok_loopback` only (today's code). Caught by the
  proxy-choice case.
- `MG_PLANT_4072_RANGE_LEFT_OUT`: the new ranges are skipped. Caught by the range rows.
- `MG_PLANT_4072_EMBEDDED_IGNORED`: 64:ff9b::/96 and 2002::/16 are not read. Caught by the embedded rows.

## Results

2026-12-24, slot-2b at e184ec5595 (feat/group-3-studio-window after its merge of main), Release, offscreen:
- Green: test_endpoint_policy, test_local_compatible and test_netpolicy pass
  (C:/GIT/MidiGenesis-tmp/group-logs/g3/test-green-1.log).
- planted-4072-loopback-only: test_local_compatible lanServerNeverUsesAProxy fails ("a chat request to an approved LAN
  server would go through this computer's proxy"); the other two pass (spec-handover/4072-plants-run-2026-12-24/test-plantA.log).
- planted-4072-range-left-out: test_endpoint_policy reservedRangesAreRefused fails at 0.1.2.3, and surprisesAreRefused
  (benchmark-literal-remote) fails too (test-plantB.log).
- planted-4072-embedded-ignored: test_endpoint_policy reservedRangesAreRefused fails at 64:ff9b::a00:1 (test-plantC.log).
- Each plant was applied in the slot only and reverted (`git status` empty after).

## Complexity Tracking

None.
