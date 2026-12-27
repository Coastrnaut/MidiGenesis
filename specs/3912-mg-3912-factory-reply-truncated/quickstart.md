# Quickstart: MG-3912

Run from the build folder of the Release preset (planted streams only, no real Claude Code):

```text
ctest --preset agent-ninja-release -R "^(core\.factory_run|cli\.factory_cli_route|cli\.factory_from_cell|test_claude_cli_stream|test_factory_panel)$"
```

Expected: all pass. They plant a reply cut off with text, one without text, and one cut off in its first turn and finished
in its second; the output limit error; joined songs with a good, a repeated and a lost bar; and a join that a person accepts.
