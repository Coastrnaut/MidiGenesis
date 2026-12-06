---
name: "r6-plan-experiment"
description: "Show the plan of one offline Round 6 experiment entry through the operator wrapper and stop (no run). Argument: the entry id (Exx)."
---

# Plan one experiment entry (MG-810)

Use this from the Claude desktop app (Code tab) or a terminal `claude` session on the research worktree:
`/r6-plan-experiment E01`. It only plans: the runner's dry run records the steps it would take, nothing is run for
real. Offline, 0 USD; no flag, hook or settings change is needed.

Replace `<entry>` with the entry id, `<session>` with a new session name and `<bin>` with the folder of the built
`midigenesis_ws`:

```sh
python -I scripts/experiments/studio.py op plan <entry> --session <session> --dev-bin <bin>
python -I scripts/experiments/studio.py op status --session <session>
```

Show the person the plan table from the JSON on stdout (per step: argv, expected exit, program, configuration) and the
`plan_sha256`, then stop. Exit 0 with outcome `completed` is a plan; exit 2 means a missing entry or `--dev-bin`, exit 7
an existing session (choose a new name). Do not run, retry or change the plan; to run it, use `/r6-run-experiment`.
