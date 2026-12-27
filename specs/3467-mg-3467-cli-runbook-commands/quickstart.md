# Quickstart: MG-3467

```text
ctest --preset agent-ninja-release -R "^docs\.cli_runbook" --timeout 900
```

Expected: `cli-runbook: OK commands=N` (N includes the 2 mg_real_run lines) and `cli-runbook self-test: OK`.
Manual: `mg_real_run --help` prints `commands:` and one `<command>: --opt ...` line per command.
