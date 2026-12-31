# Quickstart: Asking for help never does anything else

Never try `--help` on `lifecycle cancel` or `lifecycle run` by hand with a build from before this feature: it cancels or starts the run.

```text
ctest --preset agent-ninja-release -R "^(core\.help_request|cli\.(help_does_nothing(_ws|_studio)?|help_output|experiment_lifecycle|short_json_lines))$"
```

Expected: all green. With a plant of tasks.md the named test turns red. The rules are in [contracts/help.md](contracts/help.md).
