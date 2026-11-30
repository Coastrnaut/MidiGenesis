# Quickstart: MG-167 validation

Prerequisites: MSVC 2022, CMake presets, Qt 6 (msvc2022_64). No network access, no API key.

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-debug
ctest --preset windows-msvc-debug -R "test_provider_contract|test_provider_local|test_llm_client|test_ai|test_netpolicy|governance"
```

Expected:
- `test_provider_contract`: Claude-shaped scripted mock returns text + tool call + usage with
  `isMock`; offline provider fails `offline`; unsupported/invalid requests never reach the script;
  HTTP status and stop-reason tables match; remote fallback refused; plan fallback is `algorithmic`.
- `test_provider_local`: local compatible provider against a 127.0.0.1 mock server returns usage,
  tool calls, structured-output request fields; typed failure table (401, 403, 404, 429 + retry-after,
  500, 529, garbage, timeout, cancel, redirect, offline default) matches; zero connections where
  required.
- Historical suites unchanged and passing.

Core-only proof: `cmake --preset windows-msvc-core`, `cmake --build --preset windows-msvc-core-debug`,
`ctest --preset windows-msvc-core-debug` (contract compiles into mg_core without Qt).
