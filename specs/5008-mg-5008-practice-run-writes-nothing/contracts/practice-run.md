# Contract: practice runs and options without effect (new wording, defaults for the owner)

| Line | Output | Exit |
|---|---|---|
| `mgl compile PLAN --out FILE --dry-run` | `error: unknown option --dry-run for mgl compile; nothing was written`, then the usage | 2 |
| `mgl VERB ... --OPTION` with an option of another command | `error: unknown option --OPTION for mgl VERB; nothing was written`, then the usage | 2 |
| `factory VERB --dry-run`, VERB not `plan`, `run` or `interleave` | `factory VERB has no practice run (--dry-run); nothing was changed` | 2 |
| `factory --help` | `(--dry-run of run and interleave writes the plan for your approval, like `factory plan`; it sends and starts nothing)` | 0 |
| `studio ... --dry-run` | as today: `(dry run: nothing was written)`, `"dry_run": true`; "written" is false, 0 or empty | as the real run |

Unchanged: `mgl patch --dry-run`, `mgl fill --dry-run`, a missing value (`option --out needs a value`).
