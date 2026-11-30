# Quickstart: MG-170 validation

No outbound network; resolvers are injected; servers bind 127.0.0.1.

```powershell
cmake --build --preset windows-msvc-debug
ctest --preset windows-msvc-debug -R "test_endpoint_policy|test_netpolicy|test_llm_client|test_provider_local|test_claude_messages|governance.threat_model"
```

Expected: surprise table refused with the listed codes and canonical endpoints accepted; local
profile exact-match behaviour and persistence; rebinding refused with zero connections; TLS
configuration verify-peer/TLS1.2+; TLS to a plain listener fails; no bypass constructs in `src/`;
historical policy rows unchanged; threat model clean with T07 updated.
