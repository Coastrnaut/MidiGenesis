# Quickstart: MG-2876

Build `mg_studio_tests` (Release, agent-ninja preset), then with QT_QPA_PLATFORM=offscreen:

```text
ctest --preset agent-ninja-release -R "^(test_failover_destination|test_consent_gate|test_provider_entrypoints|test_key_file|test_payload_inspector|test_redirect_allowlist|test_endpoint_policy|core\.failover_policy_standalone|core\.privacy_summary|governance\.architecture)$"
```

Expected: all pass. Planted fault: let the planted resolver answer loopback on both calls in scenario 2; the test must fail
(two requests seen).
