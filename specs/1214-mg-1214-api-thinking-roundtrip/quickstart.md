# Quickstart: MG-1214

Build (slot rules, build token, Release only), then:

```text
ctest --preset agent-ninja-release -R "^test_api_thinking_roundtrip$|^test_claude_messages$|^test_claude_stream" --timeout 900
```

Expected: the replay case shows the thinking + text + tool_use blocks in the second request in the same order with the
same thinking and signature values; the no-thinking fixtures give byte-identical bodies; streamed and non-streamed
parses give equal blocks; the planted thinking string is absent from loop results and logs.
