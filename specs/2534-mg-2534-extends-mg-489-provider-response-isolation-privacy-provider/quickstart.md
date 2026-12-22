# Quickstart: MG-2534

Prerequisite: an agent Release build (`agent-ninja-release`) of mg_core_tests and mg_qt_tests.

1. `ctest --preset agent-ninja-release -R "^backlog\.r8_261\.ac0[1-6]$"` -> six passes: route table complete and layer
   two refuses unoffered tools; fingerprint byte-identical after every denied proposal; critique-only edits refused;
   local mismatch at entry 31 of 40 applies nothing; correction offers carry no model text and send nothing; repair
   sends stay within the bound and isolation denials end after 1 send.
2. `ctest --preset agent-ninja-release -R "^backlog\.r8_261\.ac01_http_redirect$"` (QT_QPA_PLATFORM=offscreen) -> every
   HTTP adapter answered with a planted loopback 302 fails with `net.redirect`, one request each.
3. Regression: `ctest -R "^(test_response_isolation|test_response_isolation_chain|test_result_ingestion|test_mcp_role_ingestion|core\.result_ingestion|backlog\.cap_0072\.ac01_enforce_host_allowlist_redirect)$"` pass unchanged.
4. Governance: `ctest -R "^governance\.(interface_index|r6_test_honesty)$"`.
No step contacts a provider: scripted mocks and fake servers on 127.0.0.1 only. See contracts/response-containment.md.
