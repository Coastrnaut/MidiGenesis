# Quickstart: MG-1209

1. Build agent-ninja-release (configure: new source).
2. `ctest -R "^test_claude_cli_(preflight|invoker|provider)$"` through the test token.
3. Expect: planted ANTHROPIC_API_KEY refused with no fake record; clean environment passes with the auth mode in the run
   result and the cell record; source scan finds no credential location.
