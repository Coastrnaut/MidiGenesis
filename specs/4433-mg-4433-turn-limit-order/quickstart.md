# Quickstart: MG-4433

Prerequisites: a Release build of mg_qt_tests in build/windows-msvc-ninja (built through the build token, after the lead's
word; no build in the first step).

1. The forced order, with the rule: run `test_cli_tool_loop` (through the test token):
   `ctest --test-dir build/windows-msvc-ninja -C Release -R "^test_cli_tool_loop$" -j 8 --timeout 900`.
   `turnLimitHoldsWhenTheCallComesFirst` passes: with budgets 1 and 3 the CLI loop runs as many tool calls as the API loop,
   ends as `limit_reached` with `tool.loop_limit`, records `enforced_by_parent` and `calls_held` above 0; a session within
   its budget ends normally with every call run once.
2. Every other row of `test_cli_tool_loop` passes unchanged (the usual order; `calls_held` is not asserted there,
   because under load a call can still arrive first and be held; on the max-turns path it is 0).
3. Planted fault (one build, reverted after): the hold always lets the call through. `turnLimitHoldsWhenTheCallComesFirst`
   turns red (2 tool calls run with a budget of 1, against the API loop's 1); the log is named in tasks.md.
