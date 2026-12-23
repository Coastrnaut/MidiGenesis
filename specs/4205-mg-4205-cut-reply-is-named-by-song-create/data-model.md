# Data model: MG-4205

## Run record (`mg.provider_run`, version unchanged; fields added)

| Field | Type | When | Meaning |
|---|---|---|---|
| `stop_reason` | string | every delivered reply | `stopReasonName` of the reply: `end_turn`, `max_tokens`, `none`, `unknown`, ... |
| `stop_reason_raw` | string | every delivered reply | the provider's own value (may be empty) |
| `cut` | bool | every delivered reply, and a `response.truncated` failure | true when the reply stopped at the output limit |
| `received_bytes` | integer | cut or malformed reply | size of the received text in bytes |
| `received_sha256` | string | cut or malformed reply | SHA-256 of the received text |
| `fence_removed` | bool | every delivered reply that was used | true when one code fence was taken off |
| `outcome` | string | always | gains the value `cut` |

No text is ever stored in the run record.

## Received reply (`received`, in a command's result only)

Without `--json` a failed command prints the same values as text on standard output (contracts/cut-reply.md); nothing is
stored either way.

The flow record keeps `cut_reply` = {`cut` true, `stop_reason`, `bytes`, `sha256`, `turn`}, never `text` (MG-4131 FR-014).

| Field | Type | Meaning |
|---|---|---|
| `text` | string | the reply text as received |
| `bytes` | integer | its size in bytes |
| `sha256` | string | its SHA-256 |
| `stop_reason` | string | as in the run record |
| `turn` | integer | 0 for the first plan turn, 1 for the repair turn (provider send: 0) |

## Reply turn (`plan.replies[]`, song create; also `replies` in the flow record and the error result)

| Field | Type | Meaning |
|---|---|---|
| `turn` | integer | 0 first turn, 1 repair turn |
| `stop_reason` | string | the reply's stop reason |
| `fence_removed` | bool | one code fence was taken off |

## States

A delivered reply is either used (`sent`), refused as `cut` (checked first) or refused as `malformed_reply`. A cut ends
the plan request; with `--fallback offline` the offline plan follows, announced with the reason
`the plan request failed (studio.provider.reply_cut)`.
