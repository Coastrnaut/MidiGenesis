# Contract: `workspace_powerloss_child` (test tool)

```text
workspace_powerloss_child <db> <saves> [--count | --kill <save> <statement> <before|after>]
```

- Opens `<db>` (creates the song workspace when the file is new), then commits `<saves>` versions on `main`, each with a
  deterministic score (`offset = existing version count`).
- After each successful commit prints `ACK <n> <version id> <envelope hash>` and flushes standard output.
- `--count`: prints `STATEMENTS <n> <k>` after save n (k = statements executed in its write transaction, COMMIT
  included).
- `--kill s k before|after`: in save s, at statement k, in that phase, terminates itself immediately with exit code 9.
- Exit codes: 0 all saves done (`DONE` printed), 9 terminated at the kill point, 2 usage, 3 open/commit error (message on
  standard error).
