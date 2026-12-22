# Contract: refused-word diagnostics (text, JSON and MCP carry the same message and hint)

| Code | Message | Hint |
|------|---------|------|
| `mgl.parse.bad_enum` | `unknown <kind> '<word as written>'` | unchanged accepted-values hint of that kind |
| `mgl.sem.unknown_role` | unchanged (`unknown track role '<role>'`) | unchanged (`roles: ...`) |
| `mgl.arr.unknown_instrument` | unchanged (`unknown instrument '<word>'`) | `did you mean <name>?` when near, else `instruments: <every name, catalog order>` |

Example after the change:

```text
plan.mgl: 6:37: error mgl.parse.bad_enum: unknown cadence 'AUTENTIC' (hint: use AUTHENTIC, HALF, PLAGAL or DECEPTIVE)
plan.mgl: 8:45: error mgl.arr.unknown_instrument: unknown instrument 'PIANO' (hint: instruments: acoustic_piano, electric_piano, ...)
```
