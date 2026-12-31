# Quickstart: MG-5373

Build `midigenesis` (preset `agent-ninja-release`), then:

```text
ctest --preset agent-ninja-release -R "mg_5373|mg4160"
```

Expected: `backlog.mg_5373.ac01_only_renames`, `ac03_names_all` and `ac04_help_and_warning` pass, and the four tests of MG-4160 pass (`same` compiles the committed plans).

By hand: compile a plan, put a part in front, compile with `--base`: no warning. Rename a part: one warning as in [contracts/messages.md](contracts/messages.md).
