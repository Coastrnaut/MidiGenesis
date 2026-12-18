# Data model: MG-3692

## Declaration (`generated` entry; chart-write request, chart-replace lane or scope entry)

| field | type | rule |
|---|---|---|
| strategy | string | a registered, enabled catalogue strategy id |
| notes | array of int | non-empty, distinct, 1-based positions in the request's (or entry's) `notes`; no position in two entries |

No other fields (refused, `chart.write.generator` / `chart.replace.generator`). At most one `generated` per request or
entry; the list may hold up to 64 entries.

## Generator object (on a generator directive of `mg.edit.trace/1`)

| field | type | note |
|---|---|---|
| strategy | string | same as the directive's `op` |
| strategy_version | int | registered version |
| catalogue_sha256 | hex64 | digest of the built-in catalogue key |
| basis | "ran" or "declared" | morph ran it; write/replace was told |
| declared_notes | int | declared only: positions declared |
| traced_notes | int | declared only: declared notes found in the result |

## Occurrence field

`generator`: "strategy@version", present only on occurrences of a generator directive (added, changed, trimmed,
reverted, or removed with reason `strategy` / removed by a full-regeneration write).

## Unchanged

Every other trace field and every trace with no generator directive.
