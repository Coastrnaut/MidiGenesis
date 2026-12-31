# Contract: `studio part alternatives` motif and register options (MG-4918)

| Option | Parameter (JSON) | Type | Rule |
|--------|------------------|------|------|
| `--motif` | `motif` | boolean | with `--context` only |
| `--register-low N` | `register_low` | string, 1-8 chars, whole number | with `--context` only; both bounds or neither |
| `--register-high N` | `register_high` | string, 1-8 chars, whole number | with `--context` only; both bounds or neither |

Refusals (exit 5, nothing written, the message ends "; nothing was written"):

| Case | Code |
|------|------|
| an option without `--context` | `regen.context_required` |
| one bound only, low above high, a bound above 127 | `regen.bad_register` |
| the register cannot hold notes that must stay | `regen.context_conflict` |
| a value that is not a whole number | `studio.validation.part` |

Output: unchanged schema. Without the options the output is byte-identical to before.
