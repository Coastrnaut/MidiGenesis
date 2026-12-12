# Contract: GEN read-only context and refusals (MG-1146)

## Diagnostic codes

| Code | Raised when | Effect |
|---|---|---|
| `gen.context_other_cell` | snapshot cell id differs from the validation record | call refused, refusal text to the model, 1 tool call counted |
| `gen.context_stale` | snapshot revision hash differs from the validation record | same |
| `gen.context_hidden_state` | canonical facts hash of the snapshot differs from the validation record | same |
| `gen.not_read_only` | tool declared other than `ReadOnly`, or any handler/entry reached during the call writes (workspace mutation, file write, registry call of a non-read-only tool) | same; message names the outer tool and the inner handler; song revision unchanged |
| `gen.metric_leak` | a guard-family metric is computed during the call | same; message names the family; no metric value returned |
| `gen.guard_list_invalid` | guard-family list missing, unreadable, hash mismatch, malformed, unsorted, duplicate or unknown family | GEN route stops before any provider is built: exit 7, 0 sends |
| `gen.hidden_constraint` | a tool's declared constraint id is missing from the shared facts or its text differs | census check fails (exit 5 from `gen-census`, test failure); a run whose census fails does not start |
| `gen.guard_nested` | a second guard scope is opened while one is active (programming error; never reached by the route) | the inner scope is refused; test-only |

Check order before a call: other cell, stale, hidden state, declared side effect; then the handler runs under the
guard; violations are reported in the order recorded, the first one gives the code.

## Options (`real_validation`, GEN route and `gen-census`)

| Option | Value | Rule |
|---|---|---|
| `--guard-families` | path | required with the GEN route and with `gen-census`; strict (option missing, unknown or empty value: exit 2 usage) |
| `--guard-families-sha256` | 64 lowercase hex | required with `--guard-families`; mismatch: exit 7 `gen.guard_list_invalid` |

Both values are recorded in the run settings and the census header. Outside the GEN route
and `gen-census` the options are refused (exit 2), so no run silently carries an unused pin.

## Census columns added (MG-1145 census document, per offered tool)

`snapshot_read` (`validated_snapshot` | `stateless`), `metric_families` (sorted list, empty for offerable tools),
`constraints` (list of `{id, text_sha256}`), plus the header fields `guard_families_path`, `guard_families_sha256` and
`hidden_constraint_check` (`pass` | `fail` with the failing tool and id). `metrics_catalog` and every `evaluate_*`
tool never appear as offered; if present in a role set they are listed as not offerable with reason `metric_leak`.

## Consumed from MG-1133 (interface expectation; divergence note if names differ)

- A validated read-only snapshot per cell and window with: cell id, window index, revision hash, facts hash, the
  immutable score and the shared facts text including a constraint section (`id: text` lines).
- The validation record taken at window start (cell id, window index, revision hash, facts hash).
- If validation fails at window start the window does not start (MG-1134 outcome); MG-1146 is not reached.

## Guarantees

- No schema property is added for context passing; projected-schema digests of MG-1145 are unchanged.
- A refused call never returns partial handler output.
- Guard and checks run only on the GEN route; all other routes are byte-identical.
- No key file read, no provider built, transport spy 0 in every test.
