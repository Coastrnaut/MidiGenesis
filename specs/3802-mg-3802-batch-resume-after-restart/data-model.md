# Data model: batch records

## BatchRecord (`mg.ai.batch/2`)

| Field | Rule |
|---|---|
| `schema` | `mg.ai.batch/2` |
| `key` | the record's own name: 32 lowercase hex digits; also the file name |
| `created` | UTC time, `YYYY-MM-DDTHH:MM:SSZ` |
| `state` | `saved`, `submitted`, `refused`, `uncertain`, `finished`, `cancelled` |
| `batch_id` | the provider's name; not empty when submitted, finished or cancelled |
| `destination` | scheme, host and port the batch was sent to; not empty |
| `model` | not empty |
| `requests` | 1 to 100, names unique |

Each request:

| Field | Rule |
|---|---|
| `name` | 1 to 64 letters, digits, `-`, `_` |
| `fingerprint` | SHA-256 of the request: 64 lowercase hex digits |
| `input_tokens`, `output_tokens` | highest amounts, 0 or more |
| `cost`, `uncached_cost` | highest amounts, 0 or more; `null` = unknown |
| `currency` | may be empty |
| `structured` | true when a structured answer was asked for |

No field holds text of a request or answer, a key or a path.

## State changes

```text
saved -> submitted -> finished | cancelled
saved -> refused
saved -> uncertain            (unclear answer, or found at the next opening)
```

## Batch folder

`<song folder>/batches/<key>.json`, at most 64 KiB per file. Files whose name starts with `.` are leftovers of an
interrupted write and are ignored. Every other `.json` file that breaks a rule above, or whose key is not its file name, is
damaged.
