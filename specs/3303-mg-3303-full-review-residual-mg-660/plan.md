# Implementation Plan: No redirect or relay on any transport path (MG-3303)

**Branch**: `feat/r7-g005-privacy` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Close the MG-660 full-review residual ("These tested paths do not prove absence of redirects/relays in all
transports") with two proofs and no product behaviour change: (1) a source census, a CMake script test, that every
product file creating a network object is the guarded transport `src/qt/llm.cpp` or the name lookup of
`src/qt/netpolicy.cpp`, and that every web request manager in the transport is set to the manual (never follow)
redirect policy, with two planted copies that must fail; (2) one Qt test that drives each transport path of the guarded
transport (plain local GET, POST, streaming POST) against loopback fake servers: a 3xx answer ends with `net.redirect`,
the target server counts 0 connections, the request is sent once; and a relay host is refused on each path with 0
lookups and 0 connections.

## Technical Context

**Language/Version**: C++20 (MSVC), CMake 3.25+ script mode for the census
**Primary Dependencies**: Qt 6 Network (test only, existing `mg_qt_tests`), existing `tests/support/mock_http_server.h`
**Storage**: none
**Testing**: CTest: `governance.network_census` (cmake -P), `provider.redirect_relay_all_paths` (mg_qt_tests)
**Target Platform**: Windows x64 primary; Linux/macOS CI run the same tests
**Project Type**: desktop application, tests only
**Performance Goals**: census under 10 s; Qt test under 30 s
**Constraints**: zero outbound connections; loopback only; no real host resolved; mg_core untouched
**Scale/Scope**: 2 new test files, 2 registrations, 1 dropped-list check

## Constitution Check

- Principle I (Windows primary, Qt-free core): no mg_core change. PASS
- Offline default / network rules: the feature only proves them; tests use 127.0.0.1 fake servers and a resolver that
  counts lookups. PASS
- C++/CMake tooling only: census is a CMake script, no Python. PASS
- Existing goldens unchanged. PASS

Post-design re-check: unchanged, PASS.

## Project Structure

```text
tests/governance/network_census/network_census.cmake   # census + planted self-test (MODE=check|plant_file|plant_policy)
tests/governance/CMakeLists.txt or tests/CMakeLists.txt # registration of governance.network_census (+ planted runs)
tests/qt/test_transport_redirect_paths.cpp              # three paths x (redirect, relay)
tests/qt/CMakeLists.txt                                 # registration provider.redirect_relay_all_paths
```

**Structure Decision**: tests only; the census reads `src/` and `include/` of the source tree passed as `-DROOT`.

## Complexity Tracking

None.

## Results (2026-12-22, slot-2, Release Ninja build)

- governance.network_census (2237 files, 11 hits; managers 1, manual policy 1), governance.network_census_plant_file and _plant_policy (planted caught), provider.redirect_relay_all_paths and test_transport_redirect_paths (Get/Post/Stream x 301/302/307/308 refused with net.redirect, target never connected; ngrok relay hosts refused with net.relay_endpoint and 0 lookups): pass. The three census tests are listed as gate product guards in tests/gate_scope.cmake and have an honesty reason. No dropped-list rows needed (Qt and governance tests are not in the core inventory). Goldens unchanged.
