# Quickstart: MG-177 Provider resilience

No network, no API key, no model needed.

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "test_resilience|test_budget|test_provider_contract|test_claude_messages|test_consent|test_llm_client|test_provider_local|core.provider_ops"
cmake --preset windows-msvc-core; cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -R core.provider_ops
```

Expected: the failure table passes for both adapters; backoff waits equal the formula; remote
fallback gets 0 requests; historical provider suites unchanged. Real-provider failure behaviour is
validated only in MG-181 (owner-run).
