# Contract: refusals of the walks

| Commands | When | Exit | Code |
|---|---|---|---|
| `run`, `run-all`, `release assemble`, `registry`, `kit run`, `kit sanitize`, `kit recipe-callers`, `kit curate`, `kit packet`, the entry for the canary outputs | a folder can't be listed to its end, or an entry's kind can't be read | 3 | `evidence.io.list` |
| the same | a listed file whose hash or text is needed can't be read | 3 | `evidence.io.read` |
| the operator session | as in the first line | 3 | `op.io.list` |
| `ne6-operator-scan` | as in the first line | 7 | `evidence.input.unreadable` |

The text names the folder, entry or file with its path below the walked folder. No record is written after the refusal.
