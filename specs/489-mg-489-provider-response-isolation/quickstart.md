# Quickstart: validating MG-489

```powershell
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -j 16 -R "test_response_isolation|test_response_isolation_chain|test_provider_factory|test_structured|test_tool_use|test_claude|test_local_compatible|test_provider_entrypoints|test_composer_session|test_orch|core.provider_routing"
cmake --build --preset windows-msvc-core-debug -j 16; ctest --preset windows-msvc-core-debug -R core.provider_routing
```

Expected results:
- Every adversarial fixture is denied with its code. Clean fixtures pass unchanged.
- Through a chain, a denial keeps usage and drops content, and its message has no model text.
- Existing provider suites stay green.
