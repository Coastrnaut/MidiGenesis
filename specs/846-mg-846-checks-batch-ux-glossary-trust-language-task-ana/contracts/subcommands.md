# Contract: mg_repo_check subcommands of batch R6-270

All take `--root DIR` (default: nearest folder with CMakePresets.json) and `--self-test`. Exit 0 ok, 1 defects, 2
unreadable input / usage.

| Subcommand | Arguments | Success line | Defect lines |
|---|---|---|---|
| `ux-glossary` | - | `glossary: <have>/17 terms, <w> workflows, <f> files scanned, 0 defects` | `ERROR <class> <where>: <reason>` |
| `ux-trust` | `check` or `render` | `trust language: <l> labels, <m> messages, 0 defects` | `ERROR <class> <id>: ...` |
| `task-analysis` | `[--doc PATH] [--inventory PATH]` | `OK: 6 journeys, <s> steps, <f> failure points, all references resolve to the MG-302 inventory` | `ERROR ...` then `FAIL: <n> problem(s)` |
| `keyboard-journey` | - | `keyboard_journey_check: OK (<s> steps, <r> register rows, <o> owner checks)` | `ERROR <file>: ...` |
| `task-success` | `REPORT [--require a,b] [--record] [--require-acceptance j:c=s;...]` or `--selftest DIR` | `task_success_check: OK journeys=<n> runs=<r>` / `task_success_check: selftest OK cases=<n>` | `task_success_check: FAIL <reason>` (exit 1); usage exit 2 |

`--self-test` prints `<subcommand> self-test: OK (<n> cases)` (framework) and exits 0 when every plant is detected.
