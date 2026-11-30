# Quickstart: MG-179 Privacy and retention

No network, no key, no model.

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "test_privacy|core.provider_ops|test_provider_local|test_claude_messages|test_local_compatible|governance.threat_model"
cmake --preset windows-msvc-core; cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -R core.provider_ops
```

Expected: no seeded private string reaches the 127.0.0.1 mock; preview body == received body for both
adapters; local-only refuses the Claude endpoint with zero connections; transcript purge/delete
behave as specified; the source scan finds network code only in `src/qt/llm.cpp`.
