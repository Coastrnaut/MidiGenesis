# Contract: studio keys (MG-872)
| command | params | result | exits |
|---|---|---|---|
| keys list | ledger? | keys list result (data-model.md) | 0, 3, 4, 7 |
| keys add | args [label], key_from (stdin, clipboard), cap_usd?, owner_override?, ledger? | {label, cap_usd, active} | 0, 2, 3, 4, 5, 7 |
| keys remove | args [label], ledger? | {label, removed: true, active} | 0, 3, 4, 7 |
| keys caps | args [label], cap_usd?, owner_override?, clear_exhausted?, combined_usd? (always refused), ledger? | {label, cap_usd, exhausted} | 0, 2, 3, 4, 5, 7 |
Refusals: see plan Design 4. `--key` → exit 2 `studio.keys.key_on_command_line` (value never printed).
