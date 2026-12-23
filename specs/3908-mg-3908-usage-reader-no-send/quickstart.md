# Quickstart: MG-3908

Build `mg_core_tests mg_qt_tests midigenesis_ws midigenesis` (agent-ninja-release, through the build token), then:

```text
ctest --preset agent-ninja-release -R "usage_reader|auto_usage|mg3769|mg3773|factory|cli_usage|live_call_guard|cli_send_preview|^governance\.(interface_index|r6_test_honesty)$"
```

Expected: all pass. The planted cases (contracts/usage-reader.md) use only the fake claude; nothing real starts.
