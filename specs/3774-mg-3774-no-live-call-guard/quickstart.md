# Quickstart: validating MG-3774

Prerequisites: a configured `agent-ninja-release` build in the slot. No live call is ever made: only planted stand-ins.

1. Build `mg_core_tests mg_qt_tests mg_repo_check` through the build token.
2. Core rule: `ctest --preset agent-ninja-release -R "^core\.live_call_guard$"` - switch values, stand-in ports, marker,
   usage-argument check (planted path-shaped prompt refused).
3. Routes: `ctest ... -R "^qt\.live_call_guard"` - with the switch on, a non-stand-in program (a copy-free planted file
   without the marker) and unregistered loopback / remote HTTPS targets each give `provider.live_refused` with 0 starts
   and 0 network objects; the fake CLI and the mock server still work; with the switch off a mock factory batch keeps
   its send count and records.
4. Governance: `ctest ... -R "^governance\.no_live_calls_env$"` prints `no live calls: OK` and detects the planted test.
5. Regression: the provider, CLI, factory, usage reader, keys and spend-safety suites, then
   `ctest --preset agent-ninja-product`.
