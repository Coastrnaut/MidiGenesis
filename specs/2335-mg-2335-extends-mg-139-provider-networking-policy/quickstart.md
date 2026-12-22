# Quickstart: MG-2335

Prerequisite: an agent Release build (`agent-ninja-release`) of `test_mg2335_tool_time_allowlist` and the existing Qt
networking tests. Qt tests run with `QT_QPA_PLATFORM=offscreen` (set by the test registration).

1. `ctest --preset agent-ninja-release -R "^(backlog\.r8_062\.ac01|test_mg2335_tool_time_allowlist)$"` → passes:
   offline switch between rounds stops the loop after 1 request; allowlist removal refused with `net.not_allowlisted`
   before any lookup; a 307 in round 2 ends the loop with `net.redirect`; the look-alike table matches MG-139; a
   widening live source admits nothing new; the planted revert case fails as expected.
2. Regression: `ctest -R "^(test_netpolicy|test_endpoint_policy|test_llm_client|test_provider_local)$"` pass unchanged.
3. Governance: `ctest -R "^governance\.(interface_index|r6_test_honesty)$"` (no new interface; the alias uses the QtTest
   exit code, not a pass regex).

No step contacts a provider: stand-in servers on 127.0.0.1 and planted resolvers only.
