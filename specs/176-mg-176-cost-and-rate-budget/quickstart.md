# Quickstart: MG-176 Cost and rate budget

Prerequisites: configured `windows-msvc` presets (Qt 6 MSVC x64). No network, no API key, no model.

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "test_budget|test_budget_http|core.provider_ops"
cmake --preset windows-msvc-core; cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -R core.provider_ops
```

Expected:

- `test_budget`: limits fail closed, approvals one-shot, unknown price labeled, cost oracle, pace and duration with the fake clock, cancel during wait.
- `test_budget_http`: always-429 mock -> exactly 3 requests / 3 ledger attempts; 429-then-200 -> 2; spend-limit 429 -> 1; `x-should-retry: false` -> 1; `retry-after: 120` with 60 s maximum -> 1; request limit 1 -> 1.
- `core.provider_ops`: prints `provider_ops_check: OK` in the core-only build (no Qt linked).

Real provider usage (actual spend against a real account) is not exercised here; it is MG-181 and
owner-blocked.
