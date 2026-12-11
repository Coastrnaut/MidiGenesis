# MG-1212 fake CLI session scripts (synthetic)

Hand-written scripts for the `cli_bridge_fake_claude` test program (tests/tools/cli_bridge/bridge_fake_cli.cpp). They are
not recordings of a real CLI or a real model; every run with them is `mock: true`. Keys: `turns` (each `text` and
`calls` of `{name, input}` with bare tool names), `final` (end-turn text), optional `model` (reported model), `session`,
`no_result`, `resume_final` (answer of a `--resume` final turn), `init_extra_tools` (extra session-start tool names).
