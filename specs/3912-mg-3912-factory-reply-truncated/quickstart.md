# Quickstart: MG-3912

Run from the build folder of the Release preset (planted streams only, no real Claude Code):

```text
ctest --preset agent-ninja-release -R "^(core\.factory_run|cli\.factory_cli_route)$"
```

Expected: both pass. They plant a reply cut off with text, one without text, and one cut off in its first turn and finished
in its second.
