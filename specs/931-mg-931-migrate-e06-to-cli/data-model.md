# Data model: E06 migration (MG-931)

## Case (frozen, `lab lock-cases --mode e06`)
case, song, principal (cli|mcp), condition (adjacent|disjoint|overlapping|rt_c07_2), locks (on|off), kind, rank,
expected (commit|refuse). Document schema `midigenesis.r6.e06_cases.v1`; 990 cases.

## Pair plan (step `plan` answer, `mg.entry.e06.plan/1`)
case, status (`planned` or the old `not_observed: ...` text), lock {track, start_bar, end_bar, lo, hi},
concurrent_changes [{note, field, value}], own_changes [...], note (first own change's note id).

## MCP proposal (step `propose` answer)
case, tag, status (`ok` or `no note`), score (compact JSON text exactly as the old `json.dumps(score,
separators=(",", ":"))`).

## Pair row (step `row` answer = one cases-result.json element)
the case fields plus status, committed, error_code, refusal (lock_scope|stale|other|null), concurrent_present,
own_present, locked_intact, semantic_flags, lock, note, and concurrent_refused when set. Status values: `observed`,
`excluded: <step>`, `not_observed: <reason>`.

## steps.json additions
calls[] entries with step `cases` (the `lab lock-cases` call), `help`, `snapshot_start|pre|final`, `info`, `lock_add`, `lock_remove`, `concurrent`,
`proposal`, `mcp_read|mcp_propose|mcp_promote`, `plan|propose|row`; step files with sha256 and producer.

## Run files
cases.json (copy), cases-result.json (rows, indent 1, sorted keys), result.json.
