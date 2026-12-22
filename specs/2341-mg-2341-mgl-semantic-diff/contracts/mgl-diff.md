# Contract: `midigenesis mgl diff A B` (MG-2341)

| Case | stdout | stderr | exit |
|---|---|---|---|
| canonical forms equal | `same: A B` | (nothing) | 0 |
| canonical forms differ | `- line` / `+ line` lines, then `differ: N removed, M added` | (nothing) | 5 |
| a plan does not parse | (nothing) | the plan's diagnostics | 4 |
| a file cannot be read | (nothing) | `error: cannot read ...` | 3 |
| not two plans / unknown option | (nothing) | usage | 2 |
