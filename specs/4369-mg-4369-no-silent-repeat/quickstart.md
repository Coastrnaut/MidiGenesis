# Quickstart: checking MG-4369

Only made-up streams and the test stand-in; never the real `claude` and no provider.

1. Build (when the lead allows it), through the build token, -j 5, only the targets needed:
   `mg_core_tests mg_qt_tests midigenesis_ws`.
2. Run the targeted tests:
   `ctest --preset agent-ninja-release -R "^(core\.factory_config_dir|test_claude_cli_(stream|invoker|provider)|test_cli_tool_loop|cli\.factory_cli_(retries|route|effort)|core\.factory_run)$"`
   Expected: all pass; cli.factory_cli_retries prints `factory_cli_retries: OK`.
3. Planted faults (one build each, reverted after):
   - variable not passed: drop the 0 from the shared function; core.factory_config_dir, test_claude_cli_invoker and
     cli.factory_cli_retries turn red.
   - line not counted, two readers, one fault each: skip `system/api_retry` in the provider's reader (claude_cli_stream.cpp)
     and test_claude_cli_stream turns red; skip it in the factory's reader (factory_join.cpp) and cli.factory_cli_retries
     turns red.
4. Read an old record (any attempt of 2026-12-22): it opens and shows as before; it has no `repeats`.
5. Confirmation of what 0 does: only with one start that rides along with a send that is already approved; until then the
   guide says "asked for, not confirmed".
