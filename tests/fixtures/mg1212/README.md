# MG-1212 fake CLI session scripts (synthetic)

What this is: hand-written session scripts for the fake Claude Code program used by the bridge tests.
How to run it: nothing to run here; the test `test_cli_tool_loop` uses them (run with `ctest --preset
windows-msvc-release`).

Hand-written scripts for the `cli_bridge_fake_claude` test program (tests/tools/cli_bridge/bridge_fake_cli.cpp). They are
not recordings of a real CLI or a real model; every run with them is `mock: true`. Keys: `turns` (each `text` and
`calls` of `{name, input}` with bare tool names), `final` (end-turn text), optional `model` (reported model), `session`,
`no_result`, `resume_final` (answer of a `--resume` final turn), `init_extra_tools` (extra session-start tool names).

`repeats.json` (MG-4369, made up): `three_turn.json` with two `system/api_retry` lines after init (error unknown, no
status; rate_limit 429); the loop record counts them in `repeats`.
